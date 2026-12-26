# ALTRAterminal Module Specification

This module provides s VT100 terminal emulation. At least some of it.
It provides two main methods, `put_char(char)` and `put_string(string)`, that accepts characters and controll sequences. The strings and characters end up in an input buffer and are rendered, on every `enter` aka carriage return & linefeed (CR=0x0D & LF=0x0A). Escape and control sequences are computed immediately. Colors are not supported by now.

The terminal needs a running xserv in mode `XMODE_TEXT`. If xserv is in a different mode, all input stays in the ring buffer. Switching into `XMODE_TEXT` will compute and render all input. If the buffer is full, all subsequent inputs are silently ingored. For now the buffersize is 255 chars, including control sequences and escape sequences.

(TODO: We have to check, if we need to redirect keyboard input from a directly to ALTRAdeck connected  device, when another application is active.)

A dupterm-class could look like this:
```python
from start_xserv import xs
import ALTRAterminal

class my_dupterm(uio.IOBase):
	def __init__(self):
    self.terminal = ALTRAterminal()
    # we could switch to text-mode on xserv startup
    xs.switch_mode(xserv.XMODE_TEXT)

  ...

	def write(self, data):
    # compute console input in terminal
    self.terminal.put_string(data)
    # bring terminal directly to xserv's render-buffer
    self.terminal.render(xs.get_renderbuf())
    # wait until current render-buffer is accepted
    xs.await_transfer(2000)

		return len(data)
```

## class terminal

The class utilizes an internal ringbuffer (FiLo) where all input is taken in. 
When the ringbuffer is full, further input is silently ignored.

### Attributes

| Name       | get | set | Type  | Description                                                         |
| ---------- | --- | --- | ----- | ------------------------------------------------------------------- |
| cursor_pos | x   | x   | uint8 | Position in the current textline <br> where the next char is put to |

### Methods

- `put_char(char)`  
  Takes in a single character, puts it into the input ringbuffer and iterates the terminals input-machine. 

- `put_string(string)`  
  Takes a whole string and puts it into the input ringbuffer, then the terminals input-machine is started and all characters are processed.

- `render(xbuf buffer)`  
  If the xservers mode is XMODE_TEXT, the command_buffer is rendered to the given xbuf. 
  
### Escape Sequences (0x1B 0x5B, aka `\[`)

| Code Hex       | ASCII   | Description                           |
| -------------- | ------- | ------------------------------------- |
| 1B 5B 4B       | `\[K`   | Del Key. Erase to end of current line |
| 1B 5B 31 38 44 | `\[18D` | Move Cursor 18 chars left             |
| 08             |         | Backspace                             |
| 1B 5B 4B       | `\[K`   | Arrow left                            |
| 1B 5B 4B       | `\[K`   | Arrow right                           |

