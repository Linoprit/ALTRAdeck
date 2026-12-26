import uio
import os
from micropython import const
import mount_sd

# from dupterm_test import test_dupterm as dp
# import os
# os.dupterm(dp())

_MP_STREAM_POLL = const(3)
_MP_STREAM_POLL_RD = const(0x0001)


class dupterm_wf(uio.IOBase):
  def __init__(self):
    self.rx_buf = bytearray()
    self.tx_buf = bytearray()
    self.closed = False
    self.file = open("/sd/dupterm_out.txt", "a")

  def feed(self, data):
    """Externe Eingabe (z. B. Befehle für die REPL) einspeisen."""
    self.rx_buf.extend(data)
    if hasattr(os, "dupterm_notify"):
      os.dupterm_notify(None)

  def readinto(self, buf):
    if not self.rx_buf:
      return None  # Kein EOF (0), sonst Soft-Reset!
    n = min(len(buf), len(self.rx_buf))
    buf[:n] = self.rx_buf[:n]
    del self.rx_buf[:n]
    return n

  def write(self, data):
    self.tx_buf.extend(data)
    self.file.write(data)
    self.file.flush()  # Sicherstellen, dass die Daten sofort geschrieben werden
    return len(data)

  def ioctl(self, op, arg):
    if op == _MP_STREAM_POLL:
      return _MP_STREAM_POLL_RD if self.rx_buf else 0
    return 0

  def close(self):
    self.file.close()
    self.closed = True

def run():
	os.dupterm(dupterm_wf())


run()
