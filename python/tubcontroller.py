import atexit
import pigpio
from enum import Enum
from time import sleep
from tub import Tub, CirculationSpeed
from tubcontrolpanel import TubControlPanel

class CirculationMode(Enum):
    off = 0
    slow = 1
    fast = 2

class TubHeatMode(Enum):
    standby = 0,
    ready = 1

class TubController(object):
    def __init__(self, gpio = pigpio.pi()):
        self.gpio = gpio
        self.tub = Tub(gpio)
        self.circulation_mode = CirculationMode.off
        self.heat_mode = TubHeatMode.standby
        self.jets_on = False
        self.pump_timeout_duration = 30 * 60
        self.standby_setpoint = 7
        self.ready_setpoint = 38
        self.lights_on = False
        self.pump_timeout_time = None

    @property
    def heat_required(self):
        MAX_TEMP = 40

        if self.heat_mode == TubHeatMode.standby:
            return self.tub.temperature < min(self.standby_setpoint, MAX_TEMP)
        else:
            return self.tub.temperature < min(self.ready_setpoint, MAX_TEMP)

    def reset_pump_timeout():
        self.pump_timeout_time = time() + self.pump_timeout_duration

    def reset(self):
        self.tub.heater = False
        self.tub.circulation_pump = False
        self.tub.circulation_speed = CirculationSpeed.low
        self.tub.jet_pumps = False
        self.tub.lights = False

    def update(self):
        # cancel manual circulation and jets after a fixed timeout
        if self.pump_timeout_time != None and time() > self.timeout_time:
            self.pump_timeout_time = None
            self.circulation_mode = CirculationMode.off
            self.jets_on = False
            self.lights_on = False

        # set  
        self.tub.heater = self.heat_required and self.tub.has_flow

        self.tub.circulation_pump = self.heat_required or self.circulation_mode != CirculationMode.off

        if self.circulation_mode == CirculationMode.fast:
            self.tub.circulation_speed = CirculationSpeed.high
        else:
            self.tub.circulation_speed = CirculationSpeed.low

        self.tub.jet_pumps = self.jets_on
        self.tub.lights = self.lights_on

if __name__ == '__main__':
    controller = TubController()
    # panel = TubControlPanel(controller)

    atexit.register(controller.reset)

    while True:
        # panel.update()
        controller.update()

        sleep(0.1)
