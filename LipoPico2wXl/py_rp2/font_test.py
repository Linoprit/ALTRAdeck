import time
from time import ticks_ms
import altra
from altra import fxbuf as fx
from altra import fxbufset as fxset
from altra import sprite as sprite
from altra import types as tp
from start_xserv import xs

font_list = [
    "Font16",
    "minecraft_11",
    "minecraft_14",
    "minecraft_15",
    "minecraft_16",
    "mono_terminal_10",
    "mono_terminal_11",
    "mono_terminal_13",
    "mono_terminal_15",    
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
