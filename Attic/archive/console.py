import altra
from altra import fxbuf as fx
from altra import fxbufset as fxset
from altra import sprite as sprite
from altra import types as tp
from start_xserv import xs
import io
import os


class CharDisplayConsole(io.IOBase):
  def __init__(self, draw_char, width, height, char_width, line_height, clear_rect=None):
    self.draw_char = draw_char
    self.width = width
    self.height = height
    self.char_width = char_width
    self.line_height = line_height
    self.clear_rect = clear_rect  # Optional: fn(x, y, w, h)

    self.x_pos = 0
    self.y_pos = 0
    self._esc = None
    self._rx = bytearray()

  def _newline(self):
    self.x_pos = 0
    self.y_pos += self.line_height
    if self.y_pos + self.line_height > self.height:
      self.y_pos = 0
      if self.clear_rect:
          self.clear_rect(0, 0, self.width, self.height)

  def _handle_csi(self, params, cmd):
    n = int(params) if params.isdigit() else 1
    if cmd == "D":  # Cursor left
      self.x_pos = max(0, self.x_pos - n * self.char_width)
    elif cmd == "C":  # Cursor right
      self.x_pos = min(
          self.width - self.char_width,
          self.x_pos + n * self.char_width,
      )
    elif cmd == "K":  # Clear to end of line
      if self.clear_rect:
        self.clear_rect(
          self.x_pos,
          self.y_pos,
          self.width - self.x_pos,
          self.line_height
        )
      else:
        x = self.x_pos
        while x + self.char_width <= self.width:
          self.draw_char(x, self.y_pos, 0x20)
          x += self.char_width

  def write(self, buf):
    text = bytes(buf).decode("utf-8", "replace")
    for ch in text:
      if self._esc is not None:
        if self._esc == "" and ch == "[":
          self._esc = "["
        elif self._esc.startswith("["):
          if "@" <= ch <= "~":
            self._handle_csi(self._esc[1:], ch)
            self._esc = None
          else:
            self._esc += ch
        else:
          self._esc = None
        continue

      if ch == "\x1b":
        self._esc = ""
      elif ch == "\r":
        self.x_pos = 0
      elif ch == "\n":
        self._newline()
      elif ch == "\x08":
        self.x_pos = max(0, self.x_pos - self.char_width)
      elif ch == "\t":
        tab_px = 4 * self.char_width
        self.x_pos = ((self.x_pos // tab_px) + 1) * tab_px
        if self.x_pos + self.char_width > self.width:
          self._newline()
      elif ch >= " ":
        if self.x_pos + self.char_width > self.width:
          self._newline()
        self.draw_char(self.x_pos, self.y_pos, ord(ch))
        self.x_pos += self.char_width

    return len(buf)

  def readinto(self, buf):
    if not self._rx:
      return None
    n = min(len(buf), len(self._rx))
    buf[:n] = self._rx[:n]
    del self._rx[:n]
    return n


console = CharDisplayConsole(
  font_buf.draw_char,
  width=240,
  height=240,
  char_width=8,
  line_height=16,
)
os.dupterm(console, 0)