import uio
import os
from micropython import const
from start_xserv import xs
from py_rp2.ALTRAassets.scripts import char_buffers

# from dupterm_test import test_dupterm as dp
# import os
# os.dupterm(dp())
# os.dupterm(None)

_MP_STREAM_POLL = const(3)
_MP_STREAM_POLL_RD = const(0x0001)

_KEY_NEWLINE = 0x0D
_KEY_LINEFEED = 0x0A
_KEY_BACKSPACE = 0x08
_KEY_BACKSPACE_ALT = 0x7F
_KEY_ESCAPE = 0x1B
_KEY_SQBRACELEFT = 0x5B


class MyDupterm(uio.IOBase):
	def __init__(self):
		self.content_to_render = char_buffers.FixedCharBuffer()
		self.rx_buf = char_buffers.CharQueue()
		self.act_fxbuf = xs.get_renderbuf()
		self.act_fxbuf.set_font("mono_terminal_10")

	def readinto(self, buf):
		return None	# Kein EOF (0), sonst Soft-Reset!

	def write(self, data):
		self.rx_buf.push_str(data)

		while self.rx_buf.has_next():
			actChar = self.rx_buf.next()
			if actChar == _KEY_LINEFEED:
				self._procLinefeed()
			elif self.rx_buf.peek() == _KEY_NEWLINE:
				self._procNewline()
			elif (actChar == _KEY_BACKSPACE) or (actChar == _KEY_BACKSPACE_ALT):
				self._backspace()
			elif actChar == _KEY_ESCAPE:
				if self.rx_buf.peek() == _KEY_SQBRACELEFT:
					self.rx_buf.next()	# Skip the '[' character
					self._procSqrEscKeys()
				else:
					self._procEscape()
			else:
				self._accumulateChar(actChar)
		self._render_to_screen()
		return len(data)

	def ioctl(self, op, arg):
		if op == _MP_STREAM_POLL:
			return _MP_STREAM_POLL_RD if self.rx_buf else 0
		return 0

	def close(self):
		self.closed = True

	def _cls(self):
		pass

	def _procNewline(self):
		self.content_to_render.append_byte(0x0A)

	def _procLinefeed(self):
		pass	# ignore

	def _backspace(self):
		self.content_to_render.decrement_cursor()
		self.content_to_render.delete_to_end()

	def _procSqrEscKeys(self):
		# '\[ n D' und '\[K'
		next_char = self.rx_buf.next()
		if next_char == "K":
			self.content_to_render.delete_to_end()
			return

		if next_char is None or not next_char.isdigit():
			return

		digits = [next_char]
		while self.rx_buf.peek() is not None and self.rx_buf.peek().isdigit():
			digits.append(self.rx_buf.next())
		int_val = int("".join(digits))

		if self.rx_buf.peek() == "D":
			self.rx_buf.next()
			self.content_to_render.decrement_cursor(int_val)

		def _render_to_screen(self):
			pass

	def _procEscape(self, color):
		pass	# ignore

	def _accumulateChar(self, char):
		self.content_to_render.append_byte(ord(char))
