"""Tests for image rotation with transparent color fill."""

from PIL import Image
from app_parts.img_conversion.rotator import (
    trans_col_to_rgb,
    rotate_image_with_trans_color,
    rotate_collis_box_points,
)


def test_trans_col_to_rgb():
    assert trans_col_to_rgb(0x000000) == (0, 0, 0)
    assert trans_col_to_rgb(0xFF00FF) == (255, 0, 255)
    assert trans_col_to_rgb(0x123456) == (0x12, 0x34, 0x56)


def test_rotate_image_expands_and_fills_trans_color():
    # 20x10 solid white image
    img = Image.new("RGB", (20, 10), color=(255, 255, 255))
    trans_col = 0xFF00FF  # Magenta

    # Rotate 45 degrees -> bounding box expands and corners are filled with trans_col
    rotated = rotate_image_with_trans_color(img, 45.0, trans_col=trans_col)
    rw, rh = rotated.size
    assert rw > 20
    assert rh > 10

    # Corner pixel (0, 0) must be filled with trans_col
    assert rotated.getpixel((0, 0)) == (255, 0, 255)
    # Center pixel must remain white
    assert rotated.getpixel((rw // 2, rh // 2)) == (255, 255, 255)


def test_rotate_image_zero_and_90():
    img = Image.new("RGB", (20, 10), color=(10, 20, 30))

    rot0 = rotate_image_with_trans_color(img, 0.0, trans_col=0x00FF00)
    assert rot0.size == (20, 10)
    assert rot0.getpixel((0, 0)) == (10, 20, 30)

    rot90 = rotate_image_with_trans_color(img, 90.0, trans_col=0x00FF00)
    assert rot90.size == (10, 20)


def test_rotate_collis_box_points():
    # 100x100 image, point at (80, 50) -> offset (+30, 0) from center (50, 50)
    # 90 deg CCW around center maps (+30, 0) to (0, -30) -> (50, 20)
    pts = [(80, 50)]
    res = rotate_collis_box_points(pts, orig_w=100, orig_h=100, new_w=100, new_h=100, angle_deg=90.0)
    assert res == [(50, 20)]
