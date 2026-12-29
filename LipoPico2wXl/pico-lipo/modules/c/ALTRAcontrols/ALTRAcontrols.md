# ALTRAcontrols Module Specification


## class joystick
- Reads and writes config from/to `ALTRAassets/config/joystick_1.json` or `joystick_2.json`, depending on the constructor's `CTRL_JOY_1` or `CTRL_JOY_2` id.
- In the file all axis_* attributes are stored
- normalizes axis values to the range -255...+255
- debounces buttons
- If the selected config file does not exist, defaults are used: axis minimums `0`, maximums `65535`, centers at the midpoint, flags `false`, and dead zone `1000`.


## Constants

- (none)

### Enums

- `CONTROL_ID_ENUM`
  CTRL_NONE, CTRL_JOY_1, CTRL_JOY_2, CTRL_KEYBOARD

### Attributes

| Name          |  get  |  set  | Type | Description                                                                  |
| ------------- | :---: | :---: | ---- | ---------------------------------------------------------------------------- |
| axis_x_max    |   x   |   x   | int  | maximum adc value of x-axis                                                  |
| axis_x_min    |   x   |   x   | int  | minimum adc value of x-axis                                                  |
| axis_x_center |   x   |   x   | int  | measured center adc value of x-axis                                          |
| axis_y_max    |   x   |   x   | int  | maximum adc value of y-axis                                                  |
| axis_y_min    |   x   |   x   | int  | minimum adc value of y-axis                                                  |
| axis_y_center |   x   |   x   | int  | measured center adc value of y-axis                                          |
| axis_x_flip   |   x   |   x   | bool | mirror x-axis                                                                |
| axis_y_flip   |   x   |   x   | bool | mirror y-axis                                                                |
| axis_swap     |   x   |   x   | bool | swap x and y-axis                                                            |
| axis_deadzone |   x   |   x   | int  | The zone around the middle as adc value, in which the sticks values are zero |
| dead_zone     |   x   |   x   | int  | Alias for `axis_deadzone`                                                    |
| x_val         |   x   |   -   | int  | normalized x-axis value, measured in the last cycle                          |
| y_val         |   x   |   -   | int  | normalized y-axis value, measured in the last cycle                          |
| button_1      |   x   |   -   | bool | debounced state: `true` when pressed (pin low), `false` when open (pull-up high) |
| button_2      |   x   |   -   | bool | debounced state: `true` when pressed (pin low), `false` when open (pull-up high) |


### Methods

- Constructor 
  ```Python
  from altra import controls

  joystick_1 = controls.joystick(controls.CTRL_JOY_1, analog_channel_x, analog_channel_y, button_1_pin, button_2_pin)
  ```
  - `CTRL_JOY_1` or `CTRL_JOY_2` determines which joystick config file is read and written.
  - `analog_channel_x` / `analog_channel_y`: The analog channel to use for ADC measuring. Not the Pin! In Example, on a RP2350, if x-axis poti is connected to Pin 43, in the Pinout diagram there is to see, that this pin belongs to ADC A3. So `analog_channel_x` must be `3`.
  - `button_1_pin` / `button_2_pin`: Pin numbers for the buttons. Pressing a button connects its pin to ground, so its value becomes `true`. When open, the internal pull-up resistor makes its value `false`; the class enables the pull-ups.
  
- `cycle()`  
triggers the measurement cycle. ADC measures the two axis and reads the button state. The axis values are normalized to the range from -255 to +255 and stored in `x_val` and `y_val`. Values inside the inclusive range `center - dead_zone` through `center + dead_zone` are zero. Button values are debounced and stored as booleans: pressed = `true`, open = `false`.

- `calibrate()`  
  Enters the joystick axis calibration routine. To store the current values press `s`, to exit without saving `x`.
  If a calibration file exists, measuring starts from its axis ranges; otherwise it starts fresh. Move the stick several times to its limits and leave it untouched in the middle between moves. The console shows the measured raw ranges and the current mapped `x`/`y` values, including swap and flip settings.
  Press `1` to swap axes, `2` to flip the x-axis, `3` to flip the y-axis, `4` to reset the measured ranges and start measuring again, `c` to capture the current x/y readings as their centers, or `d` to enter the dead zone manually. After `d`, enter a number and press Enter; live calibration output pauses until a number is submitted. Save with `s` to persist the captured centers and other calibration values.


## Backlog
- Do we need a master class `control` that administers the config-file and values? With a central `cycle()` method and `enable_*` flags?


## Done
- ...


## ToDo
- ... 