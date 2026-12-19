import time
from time import ticks_ms
import altra
from altra import fxbuf as fx
from altra import fxbufset as fxset
from altra import sprite as sprite
from altra import types as tp
from start_xserv import xs

font_list = [
    "",
    "DigitalWF12pt7b",
    "DigitalWF24pt7b",
    "DigitalWF32pt7b",
    "DigitalWF48pt7b",
    "DigitalWF9pt7b",
    "FreeMono12pt7b",
    "FreeMono18pt7b",
    "FreeMono24pt7b",
    "FreeMono9pt7b",
    "FreeMonoBold12pt7b",
    "FreeMonoBold18pt7b",
    "FreeMonoBold24pt7b",
    "FreeMonoBold9pt7b",
    "FreeMonoBoldOblique12pt7b",
    "FreeMonoBoldOblique18pt7b",
    "FreeMonoBoldOblique24pt7b",
    "FreeMonoBoldOblique9pt7b",
    "FreeMonoOblique12pt7b",
    "FreeMonoOblique18pt7b",
    "FreeMonoOblique24pt7b",
    "FreeMonoOblique9pt7b",
    "FreeSans12pt7b",
    "FreeSans18pt7b",
    "FreeSans24pt7b",
    "FreeSans9pt7b",
    "FreeSansBold12pt7b",
    "FreeSansBold18pt7b",
    "FreeSansBold24pt7b",
    "FreeSansBold9pt7b",
    "FreeSansBoldOblique12pt7b",
    "FreeSansBoldOblique18pt7b",
    "FreeSansBoldOblique24pt7b",
    "FreeSansBoldOblique9pt7b",
    "FreeSansOblique12pt7b",
    "FreeSansOblique18pt7b",
    "FreeSansOblique24pt7b",
    "FreeSansOblique9pt7b",
    "FreeSerif12pt7b",
    "FreeSerif18pt7b",
    "FreeSerif24pt7b",
    "FreeSerif9pt7b",
    "FreeSerifBold12pt7b",
    "FreeSerifBold18pt7b",
    "FreeSerifBold24pt7b",
    "FreeSerifBold9pt7b",
    "FreeSerifBoldItalic12pt7b",
    "FreeSerifBoldItalic18pt7b",
    "FreeSerifBoldItalic24pt7b",
    "FreeSerifBoldItalic9pt7b",
    "FreeSerifItalic12pt7b",
    "FreeSerifItalic18pt7b",
    "FreeSerifItalic24pt7b",
    "FreeSerifItalic9pt7b",
    "Org_01",
    "Picopixel",
    "Tiny3x3a2pt7b",
    "TomThumb",
    # -----
    "Orbitron_Light_24",
    "Orbitron_Light_32",
    "Roboto_Thin_24",
    "Satisfy_24",
    "Yellowtail_32",
    "Font16",
    "Font32rle",
    "Font64rle",
    "Font72rle",
    "Font72x53rle",
    "Font7srle",
    ]

def create_canvas():
    font_buf = fx.fxbuf(xs.width, xs.height)
    font_bufset = fxset()
    font_bufset.add_fxbuf(font_buf)
    font_sprite = sprite(font_bufset)
    my_canvas = altra.canvas(xs, 0)
    my_canvas.add_sprite(font_sprite)

    return my_canvas

def print_text(font_buf, text):
    font_buf.fill(0)
    line_height = font_buf.get_line_height()
    y_pos = line_height
    for i in range(20):
        string_width = font_buf.draw_string(
            text, 0, y_pos, 0xFFFF, 0x0000)
        y_pos += line_height
        print(f"Frame {i}: y_pos = {y_pos} / string_width = {string_width}")


def test_font():
    print(f"mode: {xs.xmode}, width: {xs.width}, height: {xs.height}")
    my_canvas = create_canvas()

    font_bufset = my_canvas.get_content()[0].get_fxset()
    font_buf = font_bufset.get_fxbuf(0)

    for font in font_list:
        font_buf.set_font(font)
        print_text(font_buf, font)
        if not my_canvas.cycle(10000):
            print("Timed out waiting for display transfer.")
            break    
        time.sleep_ms(1000)


def show_font(font_name):
    my_canvas = create_canvas()
    font_bufset = my_canvas.get_content()[0].get_fxset()
    font_buf = font_bufset.get_fxbuf(0)
    font_buf.set_font(font_name)
    print_text(font_buf, font_name)
    my_canvas.cycle(10000)


test_font()
