# ALTRAdeck
Another computer-on-a-micro project, this one with a TFT. Based on Micropython.

Why ALTRAdeck?
- prototyping in field use; debugging, testing;
- display and attachable keyboard
- you have to go out to work on your gadget
- change configuration, setup, code, out there
- many IOs, connect to your own PCB-board
- it must be cheap, if anything goes wrong out there
- it's below Raspberry Pi. No X-Window system, no such things as a browser. Simple, simple, simple.
- it's not a retro-machine emulator. 

Requirements
- switch it on, switch it off; no long booting OS
- strong interpreter, extensible with C or C++ 
- load programs from a storage-like medium – SD card, flash file system, etc.
- keyboard and display to operate without PC
- Micropython does most of the job out of the box.
- Could be built of parts, lying around. "Sunday afternoon crash scenario".

Why playing is so important:
- The urge to play drives us
- Game creation is do diverse.
- Games need much resource. You have to push to the limits of the system.
- You managed to create a game - real world problems are easier to solve
- Learn how to get out everything out of a micro
- Start out with analyzing vintage games and bring them into the now.

Why a SOC is not the right architecture for playing games on it:
- low ressources, RAM, Flash.
- narrow interfaces to the outside
- PSRAM: no optimal access from two CPUs and DMA
- Micros are made for reliability and realtime (microseconds)


