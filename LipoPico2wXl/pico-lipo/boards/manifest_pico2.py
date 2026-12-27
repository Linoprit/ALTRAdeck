# micropython/ports/rp2/../../../
MODULES_PY = "$(BOARD_DIR)/../../modules_py"
MODULES_LOCAL = "$(BOARD_DIR)/../../modules/python"


# SD Card
require("sdcard")

# HG: removed.
# freeze(MODULES_PY, "gfx_pack.py")

freeze(MODULES_PY, "pimoroni.py")
freeze(MODULES_PY, "boot.py")

freeze(MODULES_PY, "lte.py")

freeze(MODULES_LOCAL, "ezwifi.py")

freeze(MODULES_LOCAL, "start_xserv.py")
freeze(MODULES_LOCAL, "dupterm_xserv.py")
# ALTRAassets is copied to the MPY root filesystem and imported at runtime.
