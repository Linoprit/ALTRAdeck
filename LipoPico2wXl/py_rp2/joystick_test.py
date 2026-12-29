from machine import Pin, ADC
from altra import controls
import time

# import joystick_test as js
# js.calibrate()
# js.run()

joy = controls.joystick(controls.CTRL_JOY_1, 3, 4, 2, 3)

class Joys_test:
  def __init__(self, joy_instance):
    self._joystick = joy_instance
    
  def cycle(self):
    self._joystick.cycle()

    self.x_val = self._joystick.x_val
    self.y_val = self._joystick.y_val

    self.btn1_pressed = self._joystick.button_1
    self.btn2_pressed = self._joystick.button_2
    print(f"X: {self.x_val:<5} | Y: {self.y_val:<5} | "
          f"Btn 1: {self.btn1_pressed} | Btn 2: {self.btn2_pressed}")



def run():
  local_joy = Joys_test(joy)
  while True:
    local_joy.cycle()
    time.sleep_ms(200)

def calibrate():
    joy.calibrate()