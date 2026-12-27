
from micropython import const 
from machine import Pin
import time


class ili9341:
  DISPLAY_WIDTH = const(240)
  DISPLAY_HEIGHT = const(320)

  # Command constants from ILI9341 datasheet
  NOP = const(0x00)  # No-op
  SWRESET = const(0x01)  # Software reset
  RDDID = const(0x04)  # Read display ID info
  RDDST = const(0x09)  # Read display status
  SLPIN = const(0x10)  # Enter sleep mode
  SLPOUT = const(0x11)  # Exit sleep mode
  PTLON = const(0x12)  # Partial mode on
  NORON = const(0x13)  # Normal display mode on
  RDMODE = const(0x0A)  # Read display power mode
  RDMADCTL = const(0x0B)  # Read display MADCTL
  RDPIXFMT = const(0x0C)  # Read display pixel format
  RDIMGFMT = const(0x0D)  # Read display image format
  RDSELFDIAG = const(0x0F)  # Read display self-diagnostic
  INVOFF = const(0x20)  # Display inversion off
  INVON = const(0x21)  # Display inversion on
  GAMMASET = const(0x26)  # Gamma set
  DISPLAY_OFF = const(0x28)  # Display off
  DISPLAY_ON = const(0x29)  # Display on
  SET_COLUMN = const(0x2A)  # Column address set
  SET_PAGE = const(0x2B)  # Page address set
  WRITE_RAM = const(0x2C)  # Memory write
  READ_RAM = const(0x2E)  # Memory read
  PTLAR = const(0x30)  # Partial area
  VSCRDEF = const(0x33)  # Vertical scrolling definition
  MADCTL = const(0x36)  # Memory access control
  MADCTL_BGR = const(0x08)  # Blue-Green-Red color order
  VSCRSADD = const(0x37)  # Vertical scrolling start address
  PIXFMT = const(0x3A)  # COLMOD: Pixel format set
  WRITE_DISPLAY_BRIGHTNESS = const(0x51)  # Brightness hardware dependent!
  READ_DISPLAY_BRIGHTNESS = const(0x52)
  WRITE_CTRL_DISPLAY = const(0x53)
  READ_CTRL_DISPLAY = const(0x54)
  WRITE_CABC = const(0x55)  # Write Content Adaptive Brightness Control
  READ_CABC = const(0x56)  # Read Content Adaptive Brightness Control
  WRITE_CABC_MINIMUM = const(0x5E)  # Write CABC Minimum Brightness
  READ_CABC_MINIMUM = const(0x5F)  # Read CABC Minimum Brightness
  FRMCTR1 = const(0xB1)  # Frame rate control (In normal mode/full colors)
  FRMCTR2 = const(0xB2)  # Frame rate control (In idle mode/8 colors)
  FRMCTR3 = const(0xB3)  # Frame rate control (In partial mode/full colors)
  INVCTR = const(0xB4)  # Display inversion control
  DFUNCTR = const(0xB6)  # Display function control
  PWCTR1 = const(0xC0)  # Power control 1
  PWCTR2 = const(0xC1)  # Power control 2
  PWCTRA = const(0xCB)  # Power control A
  PWCTRB = const(0xCF)  # Power control B
  VMCTR1 = const(0xC5)  # VCOM control 1
  VMCTR2 = const(0xC7)  # VCOM control 2
  RDID1 = const(0xDA)  # Read ID 1
  RDID2 = const(0xDB)  # Read ID 2
  RDID3 = const(0xDC)  # Read ID 3
  RDID4 = const(0xDD)  # Read ID 4
  GMCTRP1 = const(0xE0)  # Positive gamma correction
  GMCTRN1 = const(0xE1)  # Negative gamma correction
  DTCA = const(0xE8)  # Driver timing control A
  DTCB = const(0xEA)  # Driver timing control B
  POSC = const(0xED)  # Power on sequence control
  ENABLE3G = const(0xF2)  # Enable 3 gamma control
  PUMPRC = const(0xF7)  # Pump ratio control

  MIRROR_ROTATE = {  # MADCTL configurations for rotation and mirroring
      (False, 0): 0x80,  # 1000 0000
      (False, 90): 0xE0,  # 1110 0000
      (False, 180): 0x40,  # 0100 0000
      (False, 270): 0x20,  # 0010 0000
      (True, 0): 0xC0,   # 1100 0000
      (True, 90): 0x60,  # 0110 0000
      (True, 180): 0x00,  # 0000 0000
      (True, 270): 0xA0  # 1010 0000
  }

  def __init__(self, xserv):
    self.xserv = xserv
    self.width = self.DISPLAY_WIDTH
    self.height = self.DISPLAY_HEIGHT

  def init_display(self, rotation=0):
    xserv = self.xserv
    
    # Send initialization commands
    xserv.write_cmd(self.SWRESET)  # Software reset
    time.sleep_ms(100)
    xserv.write_cmd(self.PWCTRB, 0x00, 0xC1, 0x30)  # Pwr ctrl B
    xserv.write_cmd(self.POSC, 0x64, 0x03, 0x12, 0x81)  # Pwr on seq. ctrl
    xserv.write_cmd(self.DTCA, 0x85, 0x00, 0x78)  # Driver timing ctrl A
    xserv.write_cmd(self.PWCTRA, 0x39, 0x2C, 0x00, 0x34, 0x02)  # Pwr ctrl A
    xserv.write_cmd(self.PUMPRC, 0x20)  # Pump ratio control
    xserv.write_cmd(self.DTCB, 0x00, 0x00)  # Driver timing ctrl B
    xserv.write_cmd(self.PWCTR1, 0x23)  # Pwr ctrl 1
    xserv.write_cmd(self.PWCTR2, 0x10)  # Pwr ctrl 2
    xserv.write_cmd(self.VMCTR1, 0x3E, 0x28)  # VCOM ctrl 1
    xserv.write_cmd(self.VMCTR2, 0x86)  # VCOM ctrl 2
    self.set_rotation(rotation)
    xserv.write_cmd(self.VSCRSADD, 0x00)  # Vertical scrolling start address
    xserv.write_cmd(self.PIXFMT, 0x55)  # COLMOD: Pixel format
    xserv.write_cmd(self.FRMCTR1, 0x00, 0x18)  # Frame rate ctrl
    xserv.write_cmd(self.DFUNCTR, 0x08, 0x82, 0x27)
    xserv.write_cmd(self.ENABLE3G, 0x00)  # Enable 3 gamma ctrl
    xserv.write_cmd(self.GAMMASET, 0x01)  # Gamma curve selected
    xserv.write_cmd(self.GMCTRP1, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 
                    0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09,
                    0x00)
    xserv.write_cmd(self.GMCTRN1, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07,
                    0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36,
                    0x0F)
    xserv.write_cmd(self.SLPOUT)  # Exit sleep
    time.sleep_ms(100)
    xserv.write_cmd(self.DISPLAY_ON)  # Display on
    time.sleep_ms(100)

  def set_rotation(self, rotation):
    xserv = self.xserv
    self.rotation = self.MIRROR_ROTATE[False, rotation] | self.MADCTL_BGR
    xserv.write_cmd(self.MADCTL, self.rotation)  # Memory access ctrl
    if rotation in (90, 270):
      self.width = self.DISPLAY_HEIGHT
      self.height = self.DISPLAY_WIDTH
    else:
      self.width = self.DISPLAY_WIDTH
      self.height = self.DISPLAY_HEIGHT
    xserv.write_cmd(self.SET_COLUMN, 0, 0, (self.width - 1) >> 8,
                    (self.width - 1) & 0xFF)
    xserv.write_cmd(self.SET_PAGE, 0, 0, (self.height - 1) >> 8,
                    (self.height - 1) & 0xFF)
