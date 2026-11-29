"""Left toolbar with tool selection and dynamic tool-specific panels."""

from typing import Callable, Optional
import wx


class LeftToolbar(wx.Panel):
    """
    Left toolbar component.
    Upper area: Tool select buttons with radio-button behavior.
    Lower area: Buttons available within the active tool.
    """

    TOOL_CONVERT = "convert"
    TOOL_EDIT = "edit"
    TOOL_COLLISBOX = "collisbox"

    def __init__(self, parent: wx.Window):
        super().__init__(parent, style=wx.BORDER_THEME)
        self.SetBackgroundColour(wx.Colour(48, 50, 56))

        self.current_tool = self.TOOL_CONVERT
        self.current_collisbox_action = "add"  # 'add' or 'remove'
        self._updating_rotate_text = False

        # Callbacks - general & conversion
        self.on_tool_changed: Optional[Callable[[str], None]] = None
        self.on_import_clicked: Optional[Callable[[], None]] = None
        self.on_resize_clicked: Optional[Callable[[], None]] = None
        self.on_pick_trans_col_toggled: Optional[Callable[[bool], None]] = None
        self.on_swap_endianness_clicked: Optional[Callable[[], None]] = None
        self.on_save_fxbuf_clicked: Optional[Callable[[], None]] = None

        # Callbacks - edit image (cut & rotate)
        self.on_cut_tool_toggled: Optional[Callable[[bool], None]] = None
        self.on_cut_aspect_toggled: Optional[Callable[[bool], None]] = None
        self.on_apply_cut_clicked: Optional[Callable[[], None]] = None
        self.on_cancel_cut_clicked: Optional[Callable[[], None]] = None

        self.on_rotate_tool_toggled: Optional[Callable[[bool], None]] = None
        self.on_rotate_angle_changed: Optional[Callable[[float], None]] = None
        self.on_apply_rotate_clicked: Optional[Callable[[], None]] = None
        self.on_cancel_rotate_clicked: Optional[Callable[[], None]] = None

        # Callbacks - collis-box
        self.on_collisbox_mode_changed: Optional[Callable[[str], None]] = None
        self.on_make_ccw_clicked: Optional[Callable[[], None]] = None
        self.on_auto_hull_clicked: Optional[Callable[[], None]] = None
        self.on_clear_collisbox_clicked: Optional[Callable[[], None]] = None

        self._init_ui()

    def _init_ui(self) -> None:
        main_sizer = wx.BoxSizer(wx.VERTICAL)

        # Upper section: Tool selector title
        lbl_tools = wx.StaticText(self, label="TOOLS")
        lbl_tools.SetForegroundColour(wx.Colour(180, 185, 195))
        lbl_tools.SetFont(lbl_tools.GetFont().Bold())
        main_sizer.Add(lbl_tools, 0, wx.ALL | wx.ALIGN_CENTER_HORIZONTAL, 8)

        # Tool select buttons (radio-button behavior)
        self.btn_tool_convert = wx.ToggleButton(self, label="Image Conversion")
        self.btn_tool_edit = wx.ToggleButton(self, label="Edit Image")
        self.btn_tool_collisbox = wx.ToggleButton(self, label="Draw Collis-box")

        btn_font = self.btn_tool_convert.GetFont()
        btn_font.SetWeight(wx.FONTWEIGHT_BOLD)
        self.btn_tool_convert.SetFont(btn_font)
        self.btn_tool_edit.SetFont(btn_font)
        self.btn_tool_collisbox.SetFont(btn_font)

        self.btn_tool_convert.SetValue(True)
        self.btn_tool_edit.SetValue(False)
        self.btn_tool_collisbox.SetValue(False)

        main_sizer.Add(self.btn_tool_convert, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.BOTTOM, 6)
        main_sizer.Add(self.btn_tool_edit, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.BOTTOM, 6)
        main_sizer.Add(self.btn_tool_collisbox, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.BOTTOM, 6)

        # Separator line
        sep = wx.StaticLine(self, style=wx.LI_HORIZONTAL)
        main_sizer.Add(sep, 0, wx.EXPAND | wx.TOP | wx.BOTTOM, 8)

        # Lower section: Dynamic panels container
        self.panel_container = wx.Panel(self)
        self.container_sizer = wx.BoxSizer(wx.VERTICAL)
        self.panel_container.SetSizer(self.container_sizer)

        # Sub-panel 1: Image Conversion Actions
        self.panel_convert = wx.Panel(self.panel_container)
        conv_sizer = wx.BoxSizer(wx.VERTICAL)

        lbl_conv = wx.StaticText(self.panel_convert, label="CONVERSION ACTIONS")
        lbl_conv.SetForegroundColour(wx.Colour(180, 185, 195))
        conv_sizer.Add(lbl_conv, 0, wx.ALL | wx.ALIGN_CENTER_HORIZONTAL, 6)

        self.btn_import = wx.Button(self.panel_convert, label="Import Image...")
        self.btn_resize = wx.Button(self.panel_convert, label="Resize...")
        self.btn_swap_endian = wx.Button(self.panel_convert, label="Swap Endianness (LE/BE)")
        self.btn_pick_trans_col = wx.ToggleButton(self.panel_convert, label="🎨 Pick Trans Color")
        self.btn_save_fxbuf = wx.Button(self.panel_convert, label="Save fxbuf...")

        conv_sizer.Add(self.btn_import, 0, wx.EXPAND | wx.ALL, 4)
        conv_sizer.Add(self.btn_resize, 0, wx.EXPAND | wx.ALL, 4)
        conv_sizer.Add(self.btn_swap_endian, 0, wx.EXPAND | wx.ALL, 4)
        conv_sizer.Add(self.btn_pick_trans_col, 0, wx.EXPAND | wx.ALL, 4)
        conv_sizer.Add(self.btn_save_fxbuf, 0, wx.EXPAND | wx.ALL, 4)
        self.panel_convert.SetSizer(conv_sizer)

        # Sub-panel 2: Edit Image Actions (Cut & Rotate)
        self.panel_edit = wx.Panel(self.panel_container)
        edit_sizer = wx.BoxSizer(wx.VERTICAL)

        lbl_edit = wx.StaticText(self.panel_edit, label="EDIT IMAGE")
        lbl_edit.SetForegroundColour(wx.Colour(180, 185, 195))
        edit_sizer.Add(lbl_edit, 0, wx.ALL | wx.ALIGN_CENTER_HORIZONTAL, 6)

        # Cut Image to Size
        self.btn_cut_tool = wx.ToggleButton(self.panel_edit, label="✂ Cut Image to Size")
        edit_sizer.Add(self.btn_cut_tool, 0, wx.EXPAND | wx.ALL, 4)

        self.panel_cut_options = wx.Panel(self.panel_edit)
        cut_opts_sizer = wx.BoxSizer(wx.VERTICAL)

        self.chk_cut_aspect = wx.CheckBox(self.panel_cut_options, label="Preserve aspect ratio")
        self.chk_cut_aspect.SetForegroundColour(wx.Colour(210, 215, 225))
        cut_opts_sizer.Add(self.chk_cut_aspect, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.BOTTOM, 4)

        cut_btns_sizer = wx.BoxSizer(wx.HORIZONTAL)
        self.btn_apply_cut = wx.Button(self.panel_cut_options, label="Cut")
        self.btn_cancel_cut = wx.Button(self.panel_cut_options, label="Cancel")
        cut_btns_sizer.Add(self.btn_apply_cut, 1, wx.RIGHT, 2)
        cut_btns_sizer.Add(self.btn_cancel_cut, 1, wx.LEFT, 2)
        cut_opts_sizer.Add(cut_btns_sizer, 0, wx.EXPAND | wx.ALL, 2)

        self.panel_cut_options.SetSizer(cut_opts_sizer)
        self.panel_cut_options.Hide()
        edit_sizer.Add(self.panel_cut_options, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.BOTTOM, 4)

        sep_edit = wx.StaticLine(self.panel_edit, style=wx.LI_HORIZONTAL)
        edit_sizer.Add(sep_edit, 0, wx.EXPAND | wx.TOP | wx.BOTTOM, 6)

        # Rotate Image
        self.btn_rotate_tool = wx.ToggleButton(self.panel_edit, label="↻ Rotate Image")
        edit_sizer.Add(self.btn_rotate_tool, 0, wx.EXPAND | wx.ALL, 4)

        self.panel_rotate_options = wx.Panel(self.panel_edit)
        rot_opts_sizer = wx.BoxSizer(wx.VERTICAL)

        deg_row = wx.BoxSizer(wx.HORIZONTAL)
        lbl_deg = wx.StaticText(self.panel_rotate_options, label="Degrees:")
        lbl_deg.SetForegroundColour(wx.Colour(210, 215, 225))
        self.txt_rotate_deg = wx.TextCtrl(self.panel_rotate_options, value="0.0", style=wx.TE_PROCESS_ENTER)
        deg_row.Add(lbl_deg, 0, wx.ALIGN_CENTER_VERTICAL | wx.RIGHT, 6)
        deg_row.Add(self.txt_rotate_deg, 1, wx.ALIGN_CENTER_VERTICAL)
        rot_opts_sizer.Add(deg_row, 0, wx.EXPAND | wx.ALL, 4)

        lbl_rot_hint = wx.StaticText(self.panel_rotate_options, label="Drag in view or type °")
        lbl_rot_hint.SetForegroundColour(wx.Colour(160, 165, 175))
        rot_opts_sizer.Add(lbl_rot_hint, 0, wx.LEFT | wx.RIGHT | wx.BOTTOM, 4)

        rot_btns_sizer = wx.BoxSizer(wx.HORIZONTAL)
        self.btn_apply_rotate = wx.Button(self.panel_rotate_options, label="Rotate")
        self.btn_cancel_rotate = wx.Button(self.panel_rotate_options, label="Cancel")
        rot_btns_sizer.Add(self.btn_apply_rotate, 1, wx.RIGHT, 2)
        rot_btns_sizer.Add(self.btn_cancel_rotate, 1, wx.LEFT, 2)
        rot_opts_sizer.Add(rot_btns_sizer, 0, wx.EXPAND | wx.ALL, 2)

        self.panel_rotate_options.SetSizer(rot_opts_sizer)
        self.panel_rotate_options.Hide()
        edit_sizer.Add(self.panel_rotate_options, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.BOTTOM, 4)

        self.panel_edit.SetSizer(edit_sizer)

        # Sub-panel 3: Collis-box Actions
        self.panel_collisbox = wx.Panel(self.panel_container)
        cb_sizer = wx.BoxSizer(wx.VERTICAL)

        lbl_cb = wx.StaticText(self.panel_collisbox, label="COLLIS-BOX ACTIONS")
        lbl_cb.SetForegroundColour(wx.Colour(180, 185, 195))
        cb_sizer.Add(lbl_cb, 0, wx.ALL | wx.ALIGN_CENTER_HORIZONTAL, 6)

        self.btn_add_point = wx.ToggleButton(self.panel_collisbox, label="✚ Add Point")
        self.btn_remove_point = wx.ToggleButton(self.panel_collisbox, label="✖ Remove Point")

        self.btn_add_point.SetValue(True)
        self.btn_remove_point.SetValue(False)

        cb_sizer.Add(self.btn_add_point, 0, wx.EXPAND | wx.ALL, 4)
        cb_sizer.Add(self.btn_remove_point, 0, wx.EXPAND | wx.ALL, 4)

        sep_cb = wx.StaticLine(self.panel_collisbox, style=wx.LI_HORIZONTAL)
        cb_sizer.Add(sep_cb, 0, wx.EXPAND | wx.TOP | wx.BOTTOM, 8)

        self.btn_make_ccw = wx.Button(self.panel_collisbox, label="Ensure CCW")
        self.btn_auto_hull = wx.Button(self.panel_collisbox, label="Auto Convex Hull")
        self.btn_clear_points = wx.Button(self.panel_collisbox, label="Clear Points")

        cb_sizer.Add(self.btn_make_ccw, 0, wx.EXPAND | wx.ALL, 4)
        cb_sizer.Add(self.btn_auto_hull, 0, wx.EXPAND | wx.ALL, 4)
        cb_sizer.Add(self.btn_clear_points, 0, wx.EXPAND | wx.ALL, 4)
        self.panel_collisbox.SetSizer(cb_sizer)

        # Add subpanels to container
        self.container_sizer.Add(self.panel_convert, 1, wx.EXPAND)
        self.container_sizer.Add(self.panel_edit, 1, wx.EXPAND)
        self.container_sizer.Add(self.panel_collisbox, 1, wx.EXPAND)
        self.panel_edit.Hide()
        self.panel_collisbox.Hide()

        main_sizer.Add(self.panel_container, 1, wx.EXPAND)
        self.SetSizer(main_sizer)

        # Bind events - Tool selection
        self.btn_tool_convert.Bind(wx.EVT_TOGGLEBUTTON, lambda e: self.set_active_tool(self.TOOL_CONVERT))
        self.btn_tool_edit.Bind(wx.EVT_TOGGLEBUTTON, lambda e: self.set_active_tool(self.TOOL_EDIT))
        self.btn_tool_collisbox.Bind(wx.EVT_TOGGLEBUTTON, lambda e: self.set_active_tool(self.TOOL_COLLISBOX))

        # Bind events - Conversion
        self.btn_import.Bind(wx.EVT_BUTTON, lambda e: self.on_import_clicked and self.on_import_clicked())
        self.btn_resize.Bind(wx.EVT_BUTTON, lambda e: self.on_resize_clicked and self.on_resize_clicked())
        self.btn_swap_endian.Bind(wx.EVT_BUTTON, lambda e: self.on_swap_endianness_clicked and self.on_swap_endianness_clicked())
        self.btn_pick_trans_col.Bind(wx.EVT_TOGGLEBUTTON, self._on_pick_trans_col_toggle)
        self.btn_save_fxbuf.Bind(wx.EVT_BUTTON, lambda e: self.on_save_fxbuf_clicked and self.on_save_fxbuf_clicked())

        # Bind events - Edit Image (Cut & Rotate)
        self.btn_cut_tool.Bind(wx.EVT_TOGGLEBUTTON, self._on_cut_tool_toggle)
        self.chk_cut_aspect.Bind(wx.EVT_CHECKBOX, self._on_cut_aspect_toggle)
        self.btn_apply_cut.Bind(wx.EVT_BUTTON, lambda e: self.on_apply_cut_clicked and self.on_apply_cut_clicked())
        self.btn_cancel_cut.Bind(wx.EVT_BUTTON, lambda e: self.on_cancel_cut_clicked and self.on_cancel_cut_clicked())

        self.btn_rotate_tool.Bind(wx.EVT_TOGGLEBUTTON, self._on_rotate_tool_toggle)
        self.txt_rotate_deg.Bind(wx.EVT_TEXT, self._on_rotate_text_change)
        self.txt_rotate_deg.Bind(wx.EVT_TEXT_ENTER, self._on_rotate_text_change)
        self.btn_apply_rotate.Bind(wx.EVT_BUTTON, lambda e: self.on_apply_rotate_clicked and self.on_apply_rotate_clicked())
        self.btn_cancel_rotate.Bind(wx.EVT_BUTTON, lambda e: self.on_cancel_rotate_clicked and self.on_cancel_rotate_clicked())

        # Bind events - Collis-box
        self.btn_add_point.Bind(wx.EVT_TOGGLEBUTTON, self._on_add_point_toggled)
        self.btn_remove_point.Bind(wx.EVT_TOGGLEBUTTON, self._on_remove_point_toggled)
        self.btn_make_ccw.Bind(wx.EVT_BUTTON, lambda e: self.on_make_ccw_clicked and self.on_make_ccw_clicked())
        self.btn_auto_hull.Bind(wx.EVT_BUTTON, lambda e: self.on_auto_hull_clicked and self.on_auto_hull_clicked())
        self.btn_clear_points.Bind(wx.EVT_BUTTON, lambda e: self.on_clear_collisbox_clicked and self.on_clear_collisbox_clicked())

    def set_active_tool(self, tool: str) -> None:
        """Switch active tool panel."""
        self.current_tool = tool
        self.btn_tool_convert.SetValue(tool == self.TOOL_CONVERT)
        self.btn_tool_edit.SetValue(tool == self.TOOL_EDIT)
        self.btn_tool_collisbox.SetValue(tool == self.TOOL_COLLISBOX)

        self.panel_convert.Show(tool == self.TOOL_CONVERT)
        self.panel_edit.Show(tool == self.TOOL_EDIT)
        self.panel_collisbox.Show(tool == self.TOOL_COLLISBOX)

        if tool != self.TOOL_EDIT:
            self.set_cut_tool_active(False)
            self.set_rotate_tool_active(False)

        self.panel_container.Layout()
        self.Layout()

        if self.on_tool_changed:
            self.on_tool_changed(tool)

    def _on_pick_trans_col_toggle(self, event):
        is_toggled = self.btn_pick_trans_col.GetValue()
        if self.on_pick_trans_col_toggled:
            self.on_pick_trans_col_toggled(is_toggled)

    def set_pick_trans_col_active(self, active: bool) -> None:
        """Update toggle state of pick trans color button."""
        self.btn_pick_trans_col.SetValue(active)

    def _on_cut_tool_toggle(self, event):
        is_toggled = self.btn_cut_tool.GetValue()
        self.set_cut_tool_active(is_toggled)
        if is_toggled:
            self.set_rotate_tool_active(False)
        if self.on_cut_tool_toggled:
            self.on_cut_tool_toggled(is_toggled)

    def _on_cut_aspect_toggle(self, event):
        if self.on_cut_aspect_toggled:
            self.on_cut_aspect_toggled(self.chk_cut_aspect.GetValue())

    def set_cut_tool_active(self, active: bool) -> None:
        """Update toggle state of cut tool button and show/hide cut options."""
        self.btn_cut_tool.SetValue(active)
        self.panel_cut_options.Show(active)
        self.panel_edit.Layout()
        self.panel_container.Layout()
        self.Layout()

    def _on_rotate_tool_toggle(self, event):
        is_toggled = self.btn_rotate_tool.GetValue()
        self.set_rotate_tool_active(is_toggled)
        if is_toggled:
            self.set_cut_tool_active(False)
        if self.on_rotate_tool_toggled:
            self.on_rotate_tool_toggled(is_toggled)

    def set_rotate_tool_active(self, active: bool) -> None:
        """Update toggle state of rotate tool button and show/hide rotate options."""
        self.btn_rotate_tool.SetValue(active)
        self.panel_rotate_options.Show(active)
        if active:
            self.set_rotate_degrees(0.0)
        self.panel_edit.Layout()
        self.panel_container.Layout()
        self.Layout()

    def set_rotate_degrees(self, angle_deg: float) -> None:
        """Programmatically update the degree text box without triggering callback."""
        self._updating_rotate_text = True
        try:
            self.txt_rotate_deg.SetValue(f"{angle_deg:.1f}")
        finally:
            self._updating_rotate_text = False

    def _on_rotate_text_change(self, event):
        if self._updating_rotate_text:
            return
        raw = self.txt_rotate_deg.GetValue().strip().replace(",", ".")
        if not raw or raw in ("-", "+", ".", "-.", "+."):
            return
        try:
            deg = float(raw)
        except ValueError:
            return
        if self.on_rotate_angle_changed:
            self.on_rotate_angle_changed(deg)

    def _on_add_point_toggled(self, event):
        self.btn_add_point.SetValue(True)
        self.btn_remove_point.SetValue(False)
        self.current_collisbox_action = "add"
        if self.on_collisbox_mode_changed:
            self.on_collisbox_mode_changed("add")

    def _on_remove_point_toggled(self, event):
        self.btn_add_point.SetValue(False)
        self.btn_remove_point.SetValue(True)
        self.current_collisbox_action = "remove"
        if self.on_collisbox_mode_changed:
            self.on_collisbox_mode_changed("remove")
