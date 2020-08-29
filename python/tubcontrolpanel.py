# The control panel buttons are connected to a PCF8572. This chip only has 8 IO pins so they are shared
# between indicator LEDs and switches, connected as follows:
#
#                 +5v
#                  |
#                 1KR
#                  |
#                 led
#                  |
#  PCF8572 Px -----o
#                  |
#               switch
#                  |
#                  0v
#
# To light an LED the pin is driven LOW by writing a zero to the corresponding bit. To get the state of
# a switch we drive it HIGH, then read the value back. A closed switch have pulled the pin low. 
# Driving the input pin high turns off the LED connected to the same pin, but it is switched back on
# again too quickly to notice.
from enum import IntFlag

# button pin assignments
class TubButton(IntFlag):
    none = 0x00
    heat = 0x01
    circulation = 0x01
    jets = 0x02
    lights = 0x03
    up = 0x04
    down = 0x05
    all = heat | circulation | jets | lights | up | down

# led pin assignments
class TubIndicator(IntFlag):
    none = 0x00
    ready = 0x01
    circulation = 0x02
    jets = 0x03
    lights = 0x04
    all = ready | circulation | jets | lights

class TubControlPanel(object):
    def __init__(self, controller, address = 0x21):
        self.gpio = controller.gpio
        self.controller = controller
        self.device = controller.gpio.i2c_open(1, address)
        self.gpio.i2c_write_byte(self.device, 0xFF)
        self.previous_buttons = TubButton.none

    def prepare_led_state(self):
        state = TubIndicator.none

        if self.controller.heat_mode == TubHeatMode.ready:
            state |= TubIndicator.ready

        if self.controller.circulation_mode != CirculationMode.off:
            state |= TubIndicator.circulation

        if self.controller.jets_on:
            state |= TubIndicator.jets 

        if self.controller.lights_on:
            state |= TubIndicator.lights

        return state

    def pressed_buttons(down_buttons):
        return down_buttons & ~self.previous_buttons

    def released_buttons(down_buttons):
        return ~down_buttons & self.previous_buttons

    # set controller states according to pressed buttons
    def set_controller_states(pressed_buttons):
        if TubButton.heat & pressed_buttons:
            if self.controller.heat_mode == TubHeatMode.standby:
                self.controller.heat_mode = TubHeatMode.ready
            else:
                self.controller.heat_mode = TubHeatMode.standby

        if TubButton.circulation & pressed_buttons:
            self.controller.reset_pump_timeout()

            if self.controller.circulation_mode == CirculationMode.off:
                self.controller.circulation_mode = CirculationMode.low
            elif self.controller.circulation_mode == CirculationMode.low:
                self.controller.circulation_mode = CirculationMode.high
            else:
                self.controller.circulation_mode = CirculationMode.off

        if TubButton.jets & pressed_buttons:
            self.controller.reset_pump_timeout()
            self.controller.jets_on = not self.controller.jets_on

        if TubButton.lights & pressed_buttons:
            self.controller.lights_on = not self.controller.lights_on

        if TubButton.up & pressed_buttons:
            self.controller.ready_setpoint += 0.5

        if TubButton.down & pressed_buttons:
            self.controller.ready_setpoint -= 0.5

    def update(self):
        led_state = prepare_led_state()

        # set button pins high (this will turn off the LEDs for a moment)
        self.gpio.i2c_write_byte(self.device, TubButton.all)

        # closed switches will be pulled low
        down_buttons = TubButton(~self.gpio.i2c_read_byte(self.device)) & TubButton.all

        # turn LEDs back on
        self.gpio.i2c_write_byte(self.device, ~led_state)

        self.set_controller_states(self.pressed_buttons(down_buttons))
        self.previous_buttons = down_buttons
