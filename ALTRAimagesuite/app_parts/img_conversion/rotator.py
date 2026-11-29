"""Image rotation helpers with transparent color background expansion."""

import math
from typing import List, Tuple
from PIL import Image


def trans_col_to_rgb(trans_col: int) -> Tuple[int, int, int]:
    """Convert 24-bit RGB888 integer (0xRRGGBB) to an (R, G, B) tuple."""
    r = (trans_col >> 16) & 0xFF
    g = (trans_col >> 8) & 0xFF
    b = trans_col & 0xFF
    return (r, g, b)


def rotate_image_with_trans_color(
    image: Image.Image,
    angle_deg: float,
    trans_col: int = 0,
    resample: int = Image.Resampling.NEAREST,
) -> Image.Image:
    """
    Rotate an image around its center by `angle_deg` degrees (counter-clockwise).
    Expands the canvas to retain axis-parallel borders and fills added pixels
    with the RGB color defined by `trans_col`.
    """
    rgb_img = image.convert("RGB")
    if abs(angle_deg % 360.0) < 1e-6:
        return rgb_img.copy()

    fill_rgb = trans_col_to_rgb(trans_col)
    return rgb_img.rotate(
        angle_deg,
        resample=resample,
        expand=True,
        fillcolor=fill_rgb,
    )


def rotate_collis_box_points(
    points: List[Tuple[int, int]],
    orig_w: int,
    orig_h: int,
    new_w: int,
    new_h: int,
    angle_deg: float,
) -> List[Tuple[int, int]]:
    """
    Rotate collis-box points around the original image center by `angle_deg`
    (counter-clockwise in screen coordinates), translating to the expanded
    image center and clamping to [0, new_w - 1] x [0, new_h - 1].
    """
    if not points or new_w <= 0 or new_h <= 0:
        return []

    rad = math.radians(angle_deg)
    cos_a = math.cos(rad)
    sin_a = math.sin(rad)

    orig_cx = orig_w / 2.0
    orig_cy = orig_h / 2.0
    new_cx = new_w / 2.0
    new_cy = new_h / 2.0

    rotated_points: List[Tuple[int, int]] = []
    for px, py in points:
        dx = px - orig_cx
        dy = py - orig_cy
        rx = dx * cos_a + dy * sin_a
        ry = -dx * sin_a + dy * cos_a
        nx = max(0, min(new_w - 1, int(round(new_cx + rx))))
        ny = max(0, min(new_h - 1, int(round(new_cy + ry))))
        rotated_points.append((nx, ny))

    return rotated_points
