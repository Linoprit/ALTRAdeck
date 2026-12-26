# ALTRAxserv Module Specification

This modules responsibility is to provide a framebuffer, where modules draw in, and bring this framebuffer to a connected display. It manages the different types of display devices, interfaces and protocols.  
Xserv 

The user has to configure xserv, by providing an interface handler, the display type and additional information about pin configuration.

## class xserv

The `xserv` class is exposed by `altra.xserv`.

- In graphics modes, it launches a framebuffer-to-display worker, preferably on the second core.
- It manages the initialization of the connected display.
- It holds one or more framebuffers, where data to visualize is put in and manages the datatransfer to the display.
- It has three modes:
  - XMODE_TEXT: Direct framebuffer mode with one active buffer and synchronous transfers.
  - XMODE_GFXT: Graphics mode with touch, slower framrate, that reads back the touch from the display. If display data and touch data is connected to the same SPI, the transfer speed is limited by the touch hardware, which is usually slower than the display SPI.
  - XMODE_GFXP: Performance graphics mode, i.e. for games. Optimized SPI speed for maximum throughput, to reach an average of 25 FPS.

Discussion: Do we need a special REPL-mode instead of TEXT?

### Constants

- (none)

### Enums

- `XMODE_ENUM`  
  XMODE_NONE, XMODE_TEXT, XMODE_GFXT, XMODE_GFXP


### Attributes

| Name         | get | set | Type       | Description                               |
| ------------ | --- | --- | ---------- | ----------------------------------------- |
| display_type | x   | -   | string     | Type of the connected device, set by Ctor |
| width        | x   | -   | integer    | Display width, set by startx              |
| height       | x   | -   | integer    | Display height, set by startx             |
| rotation     | x   | -   | integer    | Display rotation in degrees               |
| xmode        | x   | x   | XMODE_ENUM | Mode in which the display works.          |

### Methods

- `xserv(spi, cs, dc, rst, bkl, bkl_on, display_type)`
  Initializes the server. All seven arguments are required and may be passed
  positionally or by keyword. `cs`, `dc`, `rst`, and `bkl` must be `machine.Pin`
  objects; xserv configures them as outputs. `bkl_on=True` means a high level
  turns the backlight on; `False` means a low level does. The backlight starts
  off (for example, `xserv(spi, cs=Pin(33), dc=Pin(31), rst=Pin(37),
  bkl=Pin(36), bkl_on=True, display_type="ili9341")`).
  - spi: Python SPI-object. Create it like
   ```spi = SPI(0, baudrate=76_000_000, sck=Pin(34), mosi=Pin(35))```
  - cs, dc, rst: Pins for chip_select, data_command, reset
  - display_type: type of the connected display, see enum for supported devices.

- `startx(int rotation=0, XMODE_ENUM xmode=XMODE_TEXT)`
  Imports `ALTRAassets.drivers.<display_type>`, constructs the matching driver with
  this xserv instance, and calls `init_display(rotation)`. The driver supplies
  `width`, `height`, and `set_rotation(rotation)`. In a graphics mode, xserv
  starts the framebuffer-to-display worker on CPU1. Rotation is one of 0, 90,
  180, or 270.

- `backlight(bool on_off)`  
  Calls the driver's optional `backlight(on_off)` method. Drivers without
  backlight support raise `AttributeError`.

- `backlight_on()`
  Turns on the backlight pin, using the active level configured by `bkl_on`.

- `backlight_off()`
  Turns off the backlight pin, using the inverse of the active level configured
  by `bkl_on`.

- `reset()`  
  Do a reset cycle with waitstates. After this call, the display must be initialized with startx(...) again.

- `set_rotation(int rotation=0)`  
  Set new display rotation. Attributes width and height are adjusted accordingly.

- `dump_to_file(string file_uri)`
  Stores the actual shown framebuffer to file. The file_uri denotes path and filename, i.e. 'results/some_filename'. The fileformat is fxbuf, which creates an image and a data-file, suffix is added automatically.

- `(fxbuf) get_renderbuf()`  
  Returns the framebuffer where the application renders. It raises
  `RuntimeError` while the preceding frame is being transferred.

- `(fxbuf or None) await_transfer(timeout_ms)`  
  Waits for the published frame transfer to finish and returns the next render
  framebuffer (the same framebuffer in XMODE_TEXT). Returns `None` on timeout. A zero timeout only checks whether
  the transfer has completed; negative timeouts raise `ValueError`. If it
  times out, call `await_transfer()` again to keep waiting; do not publish
  another frame until the pending transfer completes.

- `is_new_frame()`
  Publish the completed render buffer. Graphics modes queue its transfer;
  XMODE_TEXT transfers synchronously. Call once after drawing; then wait for
  the transfer with `await_transfer()`.

- `write_data((bytes) data)` 
  Data to transmit. DataCommand line is high.

- `write_command((byte) command, (bytes) *args)`  
  Writes a command byte followed by optional integer byte arguments. The
  DataCommand line is low for the command and high for its arguments.
  `write_cmd` is also provided as a short alias.

- `begin_transaction()`  
  Sets the cs line to select the display's spi.

- `end_transaction()`  
  Releases the displays spi. 

- `switch_mode(XMODE_ENUM mode)`  
  Switches modes after the current frame transfer has completed. Switching
  between text and graphics modes recreates the framebuffer(s), so reacquire
  render-buffer references with `get_renderbuf()`. `XMODE_NONE` stops transfers.

## How it works

### Initialization

The xserv code consists of two parts. One part, as user module, is written in
C/C++; the other is the MicroPython package named `ALTRAassets.drivers`, copied
to the MPY root filesystem and imported at runtime.

In the User-C-Modules are the xserv core functions, like the fxbuf to disply loop. 

The `ALTRAassets.drivers` package contains the initialization sequences and
constants unique to each display type.

After initializing an xserv instance, the matching MicroPython driver file is
imported from `ALTRAassets.drivers`. Its class name must match the display type. The
driver constructor accepts the xserv instance and provides
`init_display(rotation)`, `set_rotation(rotation)`, `width`, and `height`.

Each driver module must provide methods
```python
  def __init__(self, xserv):
    ...
  def init_display(self, rotation):
    ...
  def set_rotation(self, rotation):
    ...
```
The filename and the classname have to be the same. In the xserv constructor it is provided as string. 

After display initialization, xserv creates one `altra.fxbuf` framebuffer in
XMODE_TEXT and two in graphics modes. For each published frame the display
transfer sends the complete framebuffer after issuing the display's
memory-write command (`0x2c`); drivers must configure the full-screen address
window during initialization and rotation changes.



### XMODE_NONE

Initial value. Signals, that xserv is not running. The process on CPU1 is not active.
Set this, if its intended to exit the process loop.

### XMODE_GFXP Performance graphics mode

This mode is optimized to gain a framerate of 25 FPS in average. The CPU frequency is put to maximum, also the interface speed, i.e. SPI.  

Xserv utilizes double buffering. A render-buffer, in which the next frames screen contents are copied in (blitted) and a transfer-buffer, which is put to the display by a taks on CPU1.  

The xserv utilizes owns two framebuffers: an object buffer rendered by `render()` and a display buffer read by the display thread. 

The buffers are altra.fxbuffers, defined in ALTRAgraphix. 

Usually an ALTRAgraphix.canvas class connects to the xserv and communicates
with it. `canvas.render()` only draws into the current render buffer.
`canvas.cycle(timeout_ms)` then performs enabled collision checks and calls
`canvas.await_transfer(timeout_ms)`. The canvas await method signals the
rendered frame with `xserv.is_new_frame()`, waits for its transfer and buffer
swap with `xserv.await_transfer(timeout_ms)`, stores the returned render buffer
for the next frame, and returns `True` on success or `False` on timeout.

For direct xserv use, draw into `xserv.get_renderbuf()`, call
`xserv.is_new_frame()` to publish that buffer, then call
`xserv.await_transfer(timeout_ms)` to wait for the transfer and get the next
render buffer. `xserv.await_transfer()` alone only waits; it does not publish
a frame. Use either the canvas-managed flow or the direct xserv sequence, not
both for the same frame; the canvas tracks its current render-buffer reference.

The user program then calculates the next frame, moves sprites, checks
collisions and so on, and calls `canvas.cycle()` again.

So `canvas.cycle()` is the fire-and-forget convenience method, usually used.
For timing measurements, call `canvas.render()`, perform collision checks,
then call `canvas.await_transfer(timeout_ms)`. Direct xserv calls can be used
when the application manages its own render buffer and publication.

The user code with a standard cycle could look like this:
```python
while true:
  # move the spites around
  my_sprite0.move(1, 1)
  my_sprite1.move(2, -3)

  # render, check collisions, publish, and wait for the frame transfer
  success = my_canvas.cycle(timeout_ms)

  if not success:
    print("Timed out waiting for display transfer.")
    break

  # consume the collision results
  aabb_collisions = my_canvas.get_aabb_detection()
  ent_collisions = my_canvas.get_ent_detection(aabb_collisions)
  # ...

  # do something with the results
```

And like this, if the user wants to measure timings
```python
while true:
  bullet.move(0, 2)  # move some sprite

  my_canvas.render() # draw into the current render buffer

  start = ticks_ms() # measure timing
  aabb_collisions = my_canvas.do_aabb_detection()
  end = ticks_ms()
  aabb_time = end - start

  # publish the frame and wait; canvas updates its render-buffer reference.
  if not my_canvas.await_transfer(1000):
    print("Timed out waiting for display transfer.")
    break
```


### XMODE_GFXT Graphic mode with display touch

ToDo


### XMODE_TEXT Text mode

- Xserv uses one framebuffer for both rendering and display state; it does not
  allocate a second framebuffer or start the graphics worker.
- Draw directly into `xserv.get_renderbuf()`. `xserv.is_new_frame()` sends the
  complete framebuffer synchronously, and `xserv.await_transfer(timeout_ms)`
  returns the same framebuffer for continued drawing.
- No collision detection is performed in this mode. Use the framebuffer
  directly rather than the collision-detecting canvas workflow.
- Dupterm retains the most recent 255 characters of terminal output, including
  output written while xserv is in a graphics mode. On its next write after
  switching back to XMODE_TEXT, it reacquires the text framebuffer and redraws
  the retained text and current input.

For example:
```python
xs.switch_mode(xserv.XMODE_GFXP)
run_game()
xs.switch_mode(xserv.XMODE_TEXT)
print("Back in the terminal")
```

## Backlog

- Transfer dirty regions only;

## Backlog Done

(none)

