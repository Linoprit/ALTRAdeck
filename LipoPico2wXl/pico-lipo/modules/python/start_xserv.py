import machine
from machine import Pin, SPI
from altra import xserv


machine.freq(240_000_000, 240_000_000)

# 1. Configure the SPI interface
spi = SPI(0, baudrate=76_000_000, sck=Pin(34), mosi=Pin(35))

# 2. Initialize xserv(spi, cs, dc, rst, bkl, bkl_on, display_type)
#    display_type must match a driver module/class in ALTRAassets.drivers
xs = xserv(
    spi,
    cs=Pin(33),
    dc=Pin(31),
    rst=Pin(37),
    bkl=Pin(36),
    bkl_on=True,
    display_type="ili9341",
)

# 3. Start the display server (rotation: 0, 90, 180, or 270)
xs.startx(rotation=90, xmode=xserv.XMODE_TEXT)
xs.backlight_on()

# To access xserv, you need to import it in your Application
# from start_xserv import xs
