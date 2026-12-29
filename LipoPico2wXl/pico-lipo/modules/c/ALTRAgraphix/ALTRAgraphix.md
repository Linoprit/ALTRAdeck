# ALTRAgraphix Module Specification

This modules responsibility is to manage graphic objects. These objects can move, collisions between them are calculated. ALTRAgraphix connects to the ALTRAxserv and renders screen contents into the servers framebuffer.

## class fxbuf

The `fxbuf` class is exposed by `altra.fxbuf`.

The class implements the buffer protocol and owns its backing bytearray. `width` and `height` are read-only attributes.

Each fxbuf also owns a `collis_box` poly, initially empty. The polygon is saved in the `.json` metadata and restored when the fxbuf is loaded. Metadata without this field loads with an empty polygon.

### Constants

- (none)

### Enums

- (none)

### Attributes

| Name       | get | set | Type   | Description                           |
| ---------- | --- | --- | ------ | ------------------------------------- |
| width      | x   | -   | uint8  | buffer width, set by Ctor             |
| height     | x   | -   | uint8  | buffer height, set by Ctor            |
| collis_box | x   | x   | poly   | collision-box polygon                 |
| trans_col  | x   | x   | uint32 | RGB888 color, determines transparency |


### Methods

- `fxbuf(width, height)`
  allocates a zeroed, tightly packed RGB565 framebuffer.

- `get_raw()`
  returns the backing bytearray. There is no format or stride parameter.

- `trans_col` is an RGB888 transparency key, initialized to black and accessed through `get_trans_col()` and `set_trans_col(value)`.

- `get_collis_box()` and `set_collis_box(value)`
  Access the collision box. If no points are set, no collision detection is done for this object.

- `fill(color)`
  fills the framebuffer with a packed RGB565 color.

- `blit(source, x, y)`
  clips an RGB565 source to the destination and skips pixels matching `source.trans_col`.

- `save(filename, swap_endian=False)`
  writes the framebuffer bytes to `<filename>.data` and its width and height as JSON to `<filename>.json`.

- `load(filename, swap_endian=False)`
  returns a new fxbuf. A filename without a suffix or with `.data` loads the raw data and corresponding `.json` metadata. A `.bmp` filename imports a 16-bit RGB565 BMP directly; width and height are read from its header, and BMP rows are converted to framebuffer order. BMP import requires RGB565 bitfields. When `swap_endian` is true, the two bytes of each RGB565 pixel are swapped on load or save. The default is false.

- `to_rgb565(color)`
  takes an RGB888 integer (`0xRRGGBB`) and returns a tuple of red, green, and blue channels quantized to 5, 6, and 5 bits respectively.

- `to_color(red, green, blue)`
  packs three 0–255 RGB channels into an RGB888 integer (`0xRRGGBB`).

- `scroll(int x, int y)`
  scrolls the contents of the buffer by x and y pixel. Positive values scroll in direction of the coordinate system of the fxbuf,  negative values scroll it in the opposite direction. The contents, moved outside are deleted, respectively overwritten.


#### drawing functions

These methods draw directly into the selected fxbuf. All coordinates and
dimensions are integers and drawing outside the fxbuf is clipped.

For the following methods refer to
/home/harald/Documents/PlatformIO/Projects/github_and_docs/Adafruit-GFX-Library/src/Adafruit_GFX.cpp


- `draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)`

- `draw_fast_vline(int16_t x, int16_t y, int16_t h, uint16_t color)`

- `draw_fast_hline(int16_t x, int16_t y, int16_t w, uint16_t color)`

- `draw_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)`

- `fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)`

- `draw_circle(int16_t x0, int16_t y0, int16_t r, uint16_t color)`

- `fill_circle(int16_t x0, int16_t y0, int16_t r, uint16_t color)`

- `fill_quarter_circle(int16_t x0, int16_t y0, int16_t r, uint8_t corners, uint16_t color)`

- `draw_ellipse(int16_t x0, int16_t y0, int16_t rw, int16_t rh, uint16_t color)`

- `fill_ellipse(int16_t x0, int16_t y0, int16_t rw, int16_t rh, uint16_t color)`

- `draw_triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)`

- `fill_triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)`

- `draw_round_rect(int16_t x0, int16_t y0, int16_t w, int16_t h, int16_t radius, uint16_t color)`

- `fill_round_rect(int16_t x0, int16_t y0, int16_t w, int16_t h, int16_t radius, uint16_t color)`

- `draw_rotated_rect(int16_t cenX, int16_t cenY, int16_t w, int16_t h, int16_t angleDeg, uint16_t color)`

- `fill_rotated_rect(int16_t cenX, int16_t cenY, int16_t w, int16_t h, int16_t angleDeg, uint16_t color)`

- `fill_screen(uint16_t color)`


#### Displaying text

Following methods are taken from the (Adafruit-GFX-Lib)[https://github.com/adafruit/adafruit-gfx-library]. Refer to `Adafruit-GFX-Library/src/Adafruit_GFX.cpp`.

If any string or char drawing goes beyond the limits of the fxbuf it is clipped.
The built-in `mono_terminal_10` font is used by default.

- `load_font(string font_name)`
  Selects the built-in `mono_terminal_10` font or imports a converted font
  module from `ALTRAassets.fonts` on the MPY root filesystem. Pass the module
  name without the `.py` suffix, for example `fx.load_font("FreeSans12pt7b")`.
  Successfully loaded external fonts are cached and reused by later calls,
  including calls from other `fxbuf` instances. The cache keeps every loaded
  font in RAM for the lifetime of the program, so loading too many fonts can
  use a significant amount of memory. Missing files and invalid font data
  raise an exception.

- `set_font(string font_name)`
  Alias for `load_font()`.

Adafruit GFX font headers can be converted to runtime-loadable Python modules:

```sh
python3 ALTRAassets/fonts/convert_gfxfont.py <source-font-dir> --all \
  --output-dir ALTRAassets/fonts
```

The fixed-height bitmap and RLE fonts from TFT_eSPI can also be converted:

```sh
python3 ALTRAassets/fonts/convert_tft_espi_fonts.py <source-font-dir> \
  ALTRAassets/fonts Font16 Font32rle Font64rle Font72rle Font72x53rle Font7srle
```

`mono_terminal_10` is compiled into fxbuf from `mono_terminal_10.py`; selecting
it does not require loading the module from the filesystem. Font license and
attribution files are included in the font directory.

- `int draw_char(int16_t x, int16_t y, uint16_t c, uint16_t color, uint16_t bg, uint8_t size)`

- `int draw_char(int16_t x, int16_t y, uint16_t c, uint16_t color, uint16_t bg, uint8_t size_x, uint8_t size_y)`
  Draws the character and returns its horizontal advance in pixels, including
  horizontal text scaling. Use the returned width to position the next
  character.

- `set_text_size(uint8_t s)`

- `set_text_size(uint8_t sx, uint8_t sy)`

- `get_line_height()`
  Returns the current font's vertical line advance in pixels, multiplied by
  the current vertical text size. This value is independent of the string
  being drawn and can be used as the vertical scroll step for terminal-style
  text.


Following method is taken from (TFT_eSPI)[https://github.com/Bodmer/TFT_espi], refer to `TFT_eSPI/TFT_eSPI.cpp`, line 5502.

- `int draw_string(const char *string, int32_t poX, int32_t poY, uint16_t color, uint16_t bg)`
  Draws the string and returns its total horizontal advance in pixels,
  including text scaling. Add the returned width to `poX` to position the next
  string after it.
  `color` sets the foreground color, as in `draw_char()`. If omitted, it
  defaults to white (`0xffff`). `bg` sets the background color, as in
  `draw_char()`. If omitted, it defaults to black (`0`).

#### Converting fonts

in ALTRAassets are some scripts to convert different font formats to the ALTRA format. 

- `convert_ttf.py`  
  python3 pico-lipo/modules/c/ALTRAassets/convert_ttf.py VCR_OSD_MONO_1.001.ttf --size 8 -o pico-lipo/modules/c/ALTRAassets/fonts/VcrOsdMono12.py

favourites: mono_terminal_10, pixeloperator_13

### The fxbuf image-data format

Is described in ALTRAimagesuite, located in

<project-root>/ALTRAimagesuite/specification.md</project-root>

## class fxbufset

Holds an array of references to fxbuf objects. Each object may have its own width and height.

### Constants

- (none)

### Enums

- (none)

### Attributes

| Name       | get | set | Type  | Description                                 |
| ---------- | --- | --- | ----- | ------------------------------------------- |
| bufset_obj | x   | x   | fxbuf | stores the Python list backing the fxbufset |
| count      | x   |     |       | the amount of contained fxbufs              |

### Methods

- `add_fxbuf(fxbuf_object)`
  adds an existing RGB565 fxbuf to fbufs, increments count, and returns true on success.

- `set_fxbuf(fxbuf, index)`
  replaces the fxbuf at index, returning true on success or false when the object is not a framebuffer.

- `get_count()`
  return how many fxbufs are in the array.

- `get_fxbuf(index)`
  return the fxbuf with index from the array

- `load_fxbuf(string filename, int index, bool swap_endian=False)`
  loads an fxbuf and inserts it at index, or appends when index equals the current count.

- `save_fxbuf(string filename, int index, bool swap_endian=False)`
  saves the fxbuf from index to file.

- `load_fxbufset(string filename, ..., bool swap_endian=False)`
  class method that loads the given files in order and returns a new fxbufset.

- `save_fxbufset(string filename, bool swap_endian=False)`
  saves all fxbuffers with a zero-based suffix of the format '_000' (underscore and three digits).

## common class altra.types

 The module `altra.types` contains:

- `point(x, y)` with mutable integer `x` and `y` attributes.

- `box(p1, p2, p3, p4)` with four point attributes and a tuple-valued `points` attribute.

- `poly(points)` with a mutable list-valued `points` attribute containing point objects.

In Python an import could look like this:
```python
import altra.types as tp
...
my_point = tp.point(10, 20)
```

## class sprite

Imported by `altra.sprite`. A sprite represents a graphical object, that will be displayed at distinct coordinates with a distinct rotation.
(rotation of sprites is not implemented by now!)

### Constants

- (none)

### Enums

- `ALIGNMENT_ENUM`
  UP_LEFT = 0, UP_RIGHT, CENTER, LO_LEFT, LO_RIGHT

### Attributes

| Name         | get | set | Type              | Description                                                                           |
| ------------ | --- | --- | ----------------- | ------------------------------------------------------------------------------------- |
| id           | x   | -   | uint              | sprite id, generated at object construction                                           |
| name         | x   | x   | 16-byte bytearray | name of the sprite, initially empty                                                   |
| pos          | x   | x   | altra.types.point | Position                                                                              |
| z_coord      | x   | x   | integer           | higher values are drawn above lower ones.                                             |
| rotation     | -   | -   | float             | not implemented                                                                       |
| scale        | -   | -   | float             | not implemented                                                                       |
| anim_active  | x   | x   | bool              | No effect. Use it as marker that an anim runs.                                        |
| collis_group | x   | x   | integer           | Only objects within the same group can collide                                          |
| object_group | x   | x   | integer           | Selects sprites for grouped AABB detection                                              |
| static       | x   | x   | bool              | Marks a sprite that doesn't move.<br> Static objects cannot collide with one another. |
| visible      | x   | x   | bool              | whether the sprite is rendered and collides                                           |
| fx_idx       | x   | x   | integer           | points to current fxbuf in fxset                                                      |
| fxset        | x   | x   | fxbufset          | points to a fxbufset                                                                  |

### Methods

- `sprite(fxbufset)`
  Constructor, takes in an instance of a fxbufset.
  Must be called like this:
  ```python
  my_sprite = altra.sprite(fxbufset)
  ```
  Initial values: id is unique and auto-generated; pos is point(0, 0), z_coord, rotation, collis_group, object_group and fx_idx are zero, scale is 1.0, anim_active is false, static is false. The sprite has no collision polygon of its own: `get_collis_box()` and `set_collis_box(value)` access the polygon on its current fxbuf. Changing `fx_idx` selects that fxbuf's polygon.

- get_name()`
  returns the stored name as a string.

-`set_name(value)`
  accepts a string and truncates it to fit the 16-byte buffer, without splitting a UTF-8
character.

- `move(x, y)`
  adds the signed integer offsets to the current position.

- `set_pos(point)`
  puts the sprite immediately to a new position.

- `set_z_coord(int layer)`
  the z-coordinate determines in which order the sprites are drawn to the fxbuf. Sprites with lower values are drawn first, so that they are overlaid by those with higher values.

- `get_visible()` / `set_visible(bool)`
  Gets or sets whether the sprite is rendered and included in collision detection. Sprites are visible by default.

- `get_static()` / `set_static(bool)`
  Marks whether the sprite is static and does not move. Static sprites are not reported as colliding with other static sprites by AABB detection. Sprites are non-static by default.

- `get_object_group()` / `set_object_group(int)`
  Gets or sets the integer object group used by grouped AABB detection. The default is zero.

- `set_collis_box`
  set the collision-box polygon. This polygon must be convex and is used by Ent and Sta collision calculation. If no points are given, the object is ignored by these two methods.

- `set_fx_idx`
  sets directly the index of the fxbuf in the fxbufset, that will be shown.

- `inc_fx_idx()`
  increments fx_idx by one, with auto wrap-around; raises ValueError for an empty fxset.

- `dec_fx_idx()`
  decrements fx_idx by one, with auto wrap-around; raises ValueError for an empty fxset.


## class canvas

Imported by altra.canvas. The canvas acts as a container for all graphic objects.
It draws all sprites — based on their z-coordinates — into the appropriate buffer of the X server and performs collision detection, provided that it is enabled.
It communicates with the xserv module, and negotiates the double buffer switching with it.

## Constants

- (none)

### Enums

- (none)

### Attributes

| Name        | get | set | Type | Description                                           |
| ----------- | --- | --- | ---- | ----------------------------------------------------- |
| content     |     |     |      | list of sprites; ordered by z_coord, low to high;     |
| count       |     | x   |      | number of objects in content                          |
| enable_aabb | x   | x   | bool | enable Aligned Axis Bounding Box collision detection. |
| enable_sat  | x   | x   | bool | enable Separating Axis Theorem collision detection.   |
| enable_ent  | x   | x   | bool | enable Edge Normal Test collision detection.          |
| enable_pix  | x   | x   | bool | enable pixelwise collision detection.                 |
| colls_aabb  | x   |     |      | AABB Result as list of sprite id pairs.               |
| colls_sat   | x   |     |      | SAT Result as list of sprite id pairs.                |
| colls_ent   | x   |     |      | ENT Result as list of sprite id pairs.                |
| colls_pix   | x   |     |      | PIX Result as list of sprite id pairs.                |


### Methods

- `canvas(xserv, bkg_col=0)`
  Constructor. Pass an initialized `altra.xserv` instance; call `xserv.startx()`
  first so the canvas dimensions can be taken from its display. The xserv owns
  the two framebuffers; canvas does not allocate or swap them.

- `get_content()`
  Returnes the list of sprites

- `get_count()`
  Returnes how many items are in the list of sprites

- `do_aabb_detection()`
  Tests all sprite pairs on the canvas for AABB overlap. This is the cyclic
  detection path and ignores `object_group`.

- `do_aabb_detection(group_1, group_2)`
  Tests sprites with `object_group == group_1` against sprites with
  `object_group == group_2`. Sprites within the same object group are not tested
  against one another. Candidate pairs must have matching `collis_group` and
  cannot both be static.

- `do_aabb_detection(sprite_1, sprite_2)`
  Tests the two sprites directly and returns a list containing their pair when
  their AABBs overlap, or an empty list otherwise. The sprites must be visible,
  have matching `collis_group`, and cannot both be static.

- `have_collided(sprite1, sprite2, collision_result_list)`
  Returns true if that sprite pair occurs in the result list, regardless of pair order.

- `(bool) cycle(timeout_ms)`
  Renders the frame, updates enabled collision results, publishes the frame, and
  waits for the transfer. Returns `true` on success or `false` on timeout. After
  a timeout, wait with `await_transfer()` before rendering another frame.

- `render()`
  Fills the current render buffer with `bkg_col` and blits each sprite's
  selected fxbuf at its position, from content item 0 upward. It does not
  publish the frame or wait for a transfer. It raises `RuntimeError` if the
  previous frame transfer has not completed.

- `do_collision_detection()`
  Updates the collision results according to the `enable_*` flags. AABB
  detection supplies candidates for the enabled SAT, ENT, and pixelwise
  checks; if AABB detection is disabled, the other checks are also skipped.
  `cycle()` calls this after `render()`.

- `(bool) await_transfer(timeout_ms)`
  Publishes the rendered frame with `xserv.is_new_frame()`, waits for the
  transfer and buffer swap, updates the canvas's current render buffer, and
  returns `true` on success or `false` on timeout. After a timeout, call
  `await_transfer()` again to continue waiting; do not render another frame
  until the transfer completes.

- `add_sprite(sprite)`
  inserts a sprite into `content` in ascending z_coord order and updates count. If two sprites have the same z_coord, the newly added one is placed behind the existing sprite.

- `reorder_objects()`
  sorts content in ascending z_coord order, preserving the existing order of sprites with equal z_coord.

- `(sprite) find_content_by_name(string name)`
  Iterates through `contents` and returnes the object, matching `sprite.name`.

- `(sprite) find_content_by_id(int id)`
  Iterates through `contents` and returnes the object, matching `sprite.id`.

## How it works

Sprites fully outside the canvas are skipped; partially visible sprites are clipped to the canvas bounds by `fxbuf.blit()`. During each blit, pixels equal to the source fxbuf's `trans_col` are skipped. `trans_col` is an RGB888 integer (normally created with `fx.to_color`) converted to packed RGB565 before comparison.

## Collision Detection

Collision checks only consider sprites with the same `collis_group`. The first stage, Axis Aligned Bounding Box Test, uses each selected fxbuf's width and height at the sprite's position to find candidate pairs. Touching AABBs are included.
When both sprites have `static` set to true, their AABB pair is skipped.
Sprites with `visible` set to false are skipped by rendering and all collision checks.
The cyclic no-argument `do_aabb_detection()` ignores `object_group`. Explicit `do_aabb_detection(group_1, group_2)` tests only cross-object-group candidates.

`do_aabb_detection()` compares all sprite pairs and returns a list of `(sprite_a, sprite_b)` tuples whose AABBs overlap. `do_sat_detection(pairs)` and `do_ent_detection(pairs)` apply respectively the Separating Axis Theorem and Edge Normal (Half-Space) Test to candidate pairs, returning a list of intersecting sprite pairs. Touching polygons count as intersecting.

The SAT and ENT detection use the `collis_box` polygon, stored in each fxbuf.
A `collis_box` on the current fxbuf contains a convex polygon in counter-clockwise order, with points relative to the sprite position. An empty `collis_box` excludes the fxbuf from SAT and ENT checks; AABB and pixelwise checks are unaffected.

This is useful, for example, when a ship is hit by a missile and the explosion animation is going on. Only the first fxbuf of the sprite, the unharmed ship has a non-empty `collis_box`. All other frames `collis_box` are empty, so SAT and ENT no longer report collisions during the explosion.

`do_pixelwise_detection(pairs)` checks overlapping fxbuf pixels and returns pairs for which both pixels are non-transparent. The latest result lists are available through `get_aabb_collisions()`, `get_sta_collisions()`, `get_ent_collisions()`, and `get_pixelwise_collisions()`. Calling a `do_*_detection()` method also updates the corresponding stored result.

Canvas attributes `enable_aabb`, `enable_sat`, `enable_ent`, and
`enable_pixelwise` default to false. `do_collision_detection()` (and therefore
`cycle()`) refreshes the stored results; `render()` does not run collision
detection.


## Backlog

- Timing tests with different collision methods.
- Tests with corner cases of the different CD methods.
- Animation w/wo automation (Timer, Frames...);
- Tests with rotation and scaling;
- Map Sprites with tile loading, or whatever;
- Text. Convert some fonts from eTFT lib.
- Lines, circles, etc. in fxbuf
- Test for all classes and methods;

## Done

- Get data from collision tests.
