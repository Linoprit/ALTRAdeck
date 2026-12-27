import cppmem
# Switch C++ memory allocations to use MicroPython's heap
cppmem.set_mode(cppmem.MICROPYTHON)

# enable this for automatic launch of tft-terminal
# slows down i.e. Thonny 
# import dupterm_xserv
