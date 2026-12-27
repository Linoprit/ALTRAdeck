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

## Backlog

- ALTRAdeck specification;
- ALTRAsound...

## Done
