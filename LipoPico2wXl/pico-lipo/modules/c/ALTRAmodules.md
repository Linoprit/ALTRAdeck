# ALTRAmodules Specification

The ALTRAmodules are Micropython user-modules, written in C/CPP that are part of the ATRAdeck project.

## Checkout MPY source, build the firmware
```
cd <your-project-dir>/ALTRAdeck/LipoPico2wXl
git clone https://github.com/micropython/micropython.git
cd micropython
git checkout v1.29.0
git submodule update --init --recursive 
cd mpy-cross
make
```

### Build mircorpython unix

```
cd micropython/ports/unix
export LIPO_ROOT=/home/harald/Documents/PlatformIO/Projects/ALTRAdeck/LipoPico2wXl/pico-lipo/
make USER_C_MODULES=$LIPO_ROOT/modules/c/

in dir py_unix:
../micropython/ports/unix/build-standard/micropython
```

### Build raspberry pico 2

```
cd micropython/ports/rp2
export LIPO_ROOT=/home/harald/Documents/PlatformIO/Projects/ALTRAdeck/LipoPico2wXl/pico-lipo/
cmake -S . -B build-LIPO2XL -DPICO_BUILD_DOCS=0 -DUSER_C_MODULES=$LIPO_ROOT/modules/c/micropython-pico.cmake  -DMICROPY_BOARD_DIR=$LIPO_ROOT/boards/pimoroni_pico_lipo2xl_w/ -DMICROPY_BOARD=pimoroni_pico_lipo2xl_w
cmake --build build-LIPO2XL
```

## Restrictions

- Never change files in the `micropython` directory. 
- Keep the modules Python bindings in `*.c` files and their implementations in `cpp/*.cpp`.

## Modules / Programms

- ALTRAgraphix: Sprites, FxBuffers and Canvas. Everything to draw, move and collide in framebuffers.
- ALTRAxserv: Holds the framebuffers, and manages their transport to any display.
- ALTRArepl: The REPL, that ouputs to the xserv, and takes its input from some connected keyboard.
- ALTRAsound: A module to control audio output boards and delegate the programms output to these devices.
- ALTRAimagesuite: is not a MP-module, but a standalone programm for preparing the images, used for sprites

## Pinning

| Board Pin | Device Pin | Comment                      |
| :-------: | :--------: | ---------------------------- |
|    34     |  TFT-CLK   | TFT SPI Clock*               |
|    35     |  TFT-MOSI  | TFT SPI Master Out Slave In* |
|    32     |  TFT-MISO  | TFT Master In Slave Out*     |
|    33     |   TFT-CS   | TFT SPI Chip Select          |
|    31     |   TFT-DC   | TFT Data / Command           |
|    37     |  TFT-RST   | TFT Reset                    |
|    36     |  TFT-BKL   | TFT Backlight                |
|    15     |    T-CS    | TFT Touch Chip Select        |
|    14     |   T-IRQ    | TFT Touch IRQ                |
|    13     |   SD-CS    | SD Card Chip Select          |
|    12     |  SD-MISO   | SD Card Master In Slave Out  |
|    11     |  SD-MOSI   | SD Card Master Out Slave In  |
|    10     |   SD-CLK   | SD Card Clock                |
|     2     |  Button_1  | Internal Pull-Up**           |
|     3     |  Button_2  | Internal Pull-Up             |
|    44     |   AXS-X    | Joystick X-Axis              |
|    45     |   AXS-Y    | Joystick Y-Axis              |

\* Display and Touch SPI are in parallel. Refer to this [Workaround TFT SPI Miso Problem](https://forum.arduino.cc/t/tft-spi-miso-problem/1297390), or do not connect TFT MISO. We don't use reading data from the display.

\*\* Joystick pushbutton is also tied to Button_1.

## Backlog

- ALTRAdeck specification
- Canvas dirty regions
- Terminal Lock (Ctrl + S / XOFF) and Unlock (Ctrl + Q / XON)
- Raspberry display
- Schematics with Joystic controller
- ALTRAsound...

- Arkanoid clone
  
```python
import math


def check_brick_collision(ball, brick, min_vy=1.5):
    """
    ball: dict mit x, y, r, vx, vy
    brick: dict mit x, y, w, h (x, y = obere linke Ecke)
    min_vy: Mindestgeschwindigkeit in Y-Richtung, um endlose Horizontal-Loops zu vermeiden
    """
    # 1. Nächsten Punkt (cx, cy) auf dem Stein zum Ballmittelpunkt finden
    cx = max(brick["x"], min(ball["x"], brick["x"] + brick["w"]))
    cy = max(brick["y"], min(ball["y"], brick["y"] + brick["h"]))

    # 2. Distanzvektor vom Steinpunkt zum Ballmittelpunkt
    dx = ball["x"] - cx
    dy = ball["y"] - cy

    # Abbruch ohne Wurzelziehen, wenn keine Kollision vorliegt (spart CPU-Zeit)
    dist_sq = dx * dx + dy * dy
    r = ball["r"]
    if dist_sq >= r * r:
        return False

    # 3. Kollision bestätigt! Normalenvektor berechnen
    dist = math.sqrt(dist_sq)

    # Sonderfall: Ballzentrum liegt exakt auf der Kante/Ecke (dist == 0)
    if dist == 0:
        nx, ny = 0.0, -1.0
    else:
        nx = dx / dist
        ny = dy / dist

    # 4. Ball aus dem Stein herausschieben (verhindert "Klebenbleiben")
    ball["x"] = cx + nx * r
    ball["y"] = cy + ny * r

    # 5. Geschwindigkeitsvektor reflektieren (v' = v - 2 * (v . n) * n)
    dot = ball["vx"] * nx + ball["vy"] * ny

    # Nur reflektieren, wenn sich der Ball auf den Stein zu bewegt
    if dot < 0:
        ball["vx"] -= 2 * dot * nx
        ball["vy"] -= 2 * dot * ny

        # 6. Optional: Zu flache Winkel nach Ecken-Abprall korrigieren
        if abs(ball["vy"]) < min_vy:
            # Gesamtgeschwindigkeit (Speed) merken
            speed = math.sqrt(ball["vx"] ** 2 + ball["vy"] ** 2)

            # Y-Richtung auf Minimum setzen (Vorzeichen beibehalten)
            ball["vy"] = min_vy if ball["vy"] >= 0 else -min_vy

            # X-Richtung anpassen, damit der Ball nicht schneller/langsamer wird
            new_vx = math.sqrt(max(0, speed**2 - ball["vy"] ** 2))
            ball["vx"] = new_vx if ball["vx"] >= 0 else -new_vx

    return True

```

## Done
