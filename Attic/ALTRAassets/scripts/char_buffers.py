class FixedCharBuffer:
	def __init__(self, size=255):
		self._buf = bytearray(size)
		self._mv = memoryview(self._buf)
		self._size = size
		self._len = 0
		self._cursor = 0

	def increment_cursor(self, step=1):
		# Bewegt Cursor nach rechts, maximal bis zum aktuellen Textende (_len)
		self._cursor = min(self._len, self._cursor + step)
		return self._cursor

	def decrement_cursor(self, step=1):
		# Bewegt Cursor nach links, minimal bis 0
		self._cursor = max(0, self._cursor - step)
		return self._cursor

	def delete_to_end(self):
		# Schneidet alles ab der aktuellen Cursor-Position ab (O(1) ohne Kopieren)
		self._len = self._cursor

	def write(self, data):
		# Schreibt an der aktuellen Cursor-Position (Überschreib-Modus)
		if isinstance(data, str):
			data = data.encode()

		space = self._size - self._cursor
		if space <= 0:
			return 0  # Puffer voll -> ignorieren

		n = min(len(data), space)
		self._mv[self._cursor : self._cursor + n] = data[:n]
		self._cursor += n
		if self._cursor > self._len:
			self._len = self._cursor
		return n

	def append_byte(self, b):
		# Einzelnes Byte an der Cursor-Position schreiben (Überschreib-Modus)
		if self._cursor < self._size:
			self._buf[self._cursor] = b
			self._cursor += 1
			if self._cursor > self._len:
				self._len = self._cursor

	def get_text(self):
		return bytes(self._mv[: self._len]).decode()

	def clear(self):
		self._len = 0
		self._cursor = 0


# ------------


class CharQueue:
	def __init__(self, text=""):
		self.text = text
		self.pos = 0

	def push_str(self, new_text):
		# Falls der Lexer häppchenweise (z.B. über UART/Repl) gefüttert wird:
		# Verarbeiteten Teil abschneiden, um RAM zu sparen
		self.text = self.text[self.pos :] + new_text
		self.pos = 0

	def peek(self, offset=0):
		# Schaut voraus, ohne das Zeichen zu verbrauchen
		idx = self.pos + offset
		if idx < len(self.text):
			return self.text[idx]
		return None  # Signalisiert EOF (End of File/Stream)

	def next(self):
		# Holt das nächste Zeichen (entspricht popleft)
		char = self.peek()
		if char is not None:
			self.pos += 1
		return char

	def has_next(self):
		return self.pos < len(self.text)
