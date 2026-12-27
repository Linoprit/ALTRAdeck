import uio
import os
from micropython import const
from start_xserv import xs


_MP_STREAM_POLL = const(3)

_KEY_NEWLINE = 0x0D
_KEY_LINEFEED = 0x0A
_KEY_BACKSPACE = 0x08
_KEY_BACKSPACE_ALT = 0x7F
_KEY_ESCAPE = 0x1B
_KEY_SQBRACELEFT = 0x5B
_KEY_CURSOR_LEFT = 0x04
_XMODE_TEXT = const(1)
_MAX_CONTENT_CHARS = const(1024)


class MyDupterm(uio.IOBase):
	def __init__(self):
		self.content = ""
		self.input = ""
		self.cursor = 0
		self.escape = None
		self.ctrl_h_cursor = None
		self.last_was_cr = False
		self.foreground = 0xFFFF
		self.background = 0

		self.act_fxbuf = xs.get_renderbuf()
		self._configure_renderbuf()
		self._render_to_screen()
		self._publish_frame()

	def _configure_renderbuf(self):
		self.act_fxbuf.set_font("mono_terminal_10")
		self.width = self.act_fxbuf.width
		self.height = self.act_fxbuf.height
		self.line_height = self.act_fxbuf.get_line_height()
		if self.line_height <= 0:
			raise RuntimeError("terminal font has an invalid line height")

		self.char_width = self.act_fxbuf.draw_string(
			"M", 0, self.line_height, self.foreground, self.background)
		if self.char_width <= 0:
			raise RuntimeError("terminal font has an invalid character width")
		self.act_fxbuf.fill(self.background)

	def readinto(self, buf):
		return None	# Kein EOF (0), sonst Soft-Reset!

	def write(self, data):
		text_mode = xs.xmode == _XMODE_TEXT
		if text_mode:
			self._refresh_renderbuf(xs.get_renderbuf())
		if isinstance(data, str):
			text = data
		else:
			text = bytes(data).decode("utf-8", "replace")
		for char in text:
			if (self.ctrl_h_cursor is not None and self.escape is None
					and char != chr(_KEY_ESCAPE)):
				self.ctrl_h_cursor = None
			if self.escape is not None:
				self._process_escape(char)
				continue

			if char == chr(_KEY_ESCAPE):
				self.escape = ""
			elif char == chr(_KEY_NEWLINE):
				self._procNewline()
				self.last_was_cr = True
			elif char == chr(_KEY_LINEFEED):
				self._procLinefeed()
				self.last_was_cr = False
			else:
				self.last_was_cr = False
				if char == chr(_KEY_BACKSPACE):
					self.ctrl_h_cursor = self.cursor
					self.cursor = max(0, self.cursor - 1)
				elif char == chr(_KEY_BACKSPACE_ALT):
					self._backspace()
				elif char >= " ":
					self._accumulateChar(char)

		if text_mode:
			self._render_to_screen()
			self._publish_frame()
		return len(data)

	def ioctl(self, op, arg):
		if op == _MP_STREAM_POLL:
			return 0
		return 0

	def close(self):
		self.closed = True

	def _cls(self):
		pass

	def _procNewline(self):
		self.content = (self.content + self.input + "\n")[-_MAX_CONTENT_CHARS:]
		self.input = ""
		self.cursor = 0

	def _procLinefeed(self):
		if not self.last_was_cr:
			self._procNewline()

	def _backspace(self):
		if self.cursor:
			self.input = self.input[:self.cursor - 1] + self.input[self.cursor:]
			self.cursor -= 1

	def _procSqrEscKeys(self):
		sequence = self.escape[1:]
		if not sequence:
			return

		command = sequence[-1]
		parameters = sequence[:-1]
		step = int(parameters) if parameters.isdigit() else 1
		if step <= 0:
			step = 1
		if command == "D":
			self.cursor = max(0, self.cursor - step)
		elif command == "C":
			self.cursor = min(len(self.input), self.cursor + step)
		elif command == "K":
			if self.ctrl_h_cursor is not None:
				self.cursor = self.ctrl_h_cursor
				self._backspace()
				self.ctrl_h_cursor = None
			elif not parameters or parameters == "0":
				self.input = self.input[:self.cursor]
			elif parameters == "1":
				self.input = self.input[self.cursor + 1:]
				self.cursor = 0
			elif parameters == "2":
				self.input = ""
				self.cursor = 0
		elif command == "~" and parameters == "3":
			if self.cursor < len(self.input):
				self.input = self.input[:self.cursor] + self.input[self.cursor + 1:]

	def _process_escape(self, char):
		if not self.escape:
			if ord(char) == _KEY_SQBRACELEFT:
				self.escape = "["
			else:
				self.escape = None
				self.ctrl_h_cursor = None
			return

		if ord(char) == _KEY_CURSOR_LEFT:
			self.escape += "D"
			self._procSqrEscKeys()
			self.ctrl_h_cursor = None
			self.escape = None
			return
		self.escape += char
		if "@" <= char <= "~":
			if char in "DCK~":
				self._procSqrEscKeys()
			if char != "K":
				self.ctrl_h_cursor = None
			self.escape = None

	def _accumulateChar(self, char):
		end = min(self.cursor + len(char), len(self.input))
		self.input = self.input[:self.cursor] + char + self.input[end:]
		self.cursor += len(char)
		excess = len(self.content) + len(self.input) - _MAX_CONTENT_CHARS
		if excess > 0:
			trimmed = min(excess, len(self.content))
			self.content = self.content[trimmed:]
			excess -= trimmed
			if excess > 0:
				self.input = self.input[excess:]
				self.cursor = max(0, self.cursor - excess)

	def _layout_text(self, text, cursor):
		lines = [""]
		row = 0
		column = 0
		columns = max(1, self.width // self.char_width)
		cursor_x = 0
		cursor_row = 0
		cursor_set = False
		for index, char in enumerate(text):
			if char != "\n" and column >= columns:
				row += 1
				column = 0
				lines.append("")
			if index == cursor:
				cursor_x = min(column, columns - 1) * self.char_width
				cursor_row = row
				cursor_set = True
			if char == "\n":
				row += 1
				column = 0
				lines.append("")
			else:
				lines[row] += char
				column += 1
		if not cursor_set:
			if column >= columns:
				row += 1
				column = 0
			cursor_x = column * self.char_width
			cursor_row = row
		return lines, cursor_x, cursor_row

	def _draw_cursor(self, x, y):
		cursor_height = 2
		cursor_y = min(y, self.height - cursor_height)
		if 0 <= x < self.width and 0 <= cursor_y:
			cursor_width = min(self.char_width, self.width - x)
			self.act_fxbuf.fill_rect(
				x, cursor_y, cursor_width, cursor_height, self.foreground)

	def _refresh_renderbuf(self, renderbuf):
		if renderbuf is not self.act_fxbuf:
			self.act_fxbuf = renderbuf
			self._configure_renderbuf()

	def _render_to_screen(self):
		text = self.content + self.input
		cursor = len(self.content) + self.cursor
		lines, cursor_x, cursor_row = self._layout_text(text, cursor)
		total_rows = max(1, self.height // self.line_height)
		display_rows = max(len(lines), cursor_row + 1)
		first_row = max(0, display_rows - total_rows)

		self.act_fxbuf.fill(self.background)
		for row in range(first_row, min(len(lines), first_row + total_rows)):
			line = lines[row]
			if line:
				self.act_fxbuf.draw_string(
					line, 0, (row - first_row + 1) * self.line_height,
					self.foreground, self.background)

		cursor_y = (cursor_row - first_row + 1) * self.line_height
		self._draw_cursor(cursor_x, cursor_y)

	def _publish_frame(self):
		xs.is_new_frame()
		renderbuf = xs.await_transfer(1000)
		if renderbuf is None:
			raise RuntimeError("timed out waiting for display transfer")
		self._refresh_renderbuf(renderbuf)


def run():
	xs.switch_mode(xs.XMODE_TEXT)
	os.dupterm(MyDupterm())
	
run()
