import atexit
import pigpio
from time import sleep
from enum import Enum
from threading import Thread
from relaycontroller import RelayController

class CirculationSpeed(Enum):
    low = 0
    high = 1

class TubRelays(Enum):
    heater = 7
    circulation_pump = 6
    circulation_fast = 5
    jet_pumps = 4
    lights = 3

class Tub(object):
    def __init__(self, gpio = pigpio.pi()):
        gpio.set_mode(4, pigpio.INPUT)
        gpio.set_pull_up_down(4, pigpio.PUD_UP)

        self.gpio = gpio
        self.relays = RelayController(self.gpio, 0x20)
        self.temperature = 0

    @property
    def has_flow(self):
        return self.gpio.read(4) == 0

    # @property
    # def temperature(self):
    #     return 20

    @property
    def heater(self):
        return self.relays.is_active(TubRelays.heater.value)

    @heater.setter
    def heater(self, value):
        return self.relays.set_active(TubRelays.heater.value, value)

    @property
    def circulation_pump(self):
        return self.relays.is_active(TubRelays.circulation_pump.value)

    @circulation_pump.setter
    def circulation_pump(self, value):
        return self.relays.set_active(TubRelays.circulation_pump.value, value)

    @property
    def circulation_speed(self):
        if self.relays.is_active(TubRelays.circulation_fast.value):
            return CirculationSpeed.high
        else:
            return CirculationSpeed.low

    @circulation_speed.setter
    def circulation_speed(self, value):
        return self.relays.set_active(TubRelays.circulation_fast.value, True if value == CirculationSpeed.high else False)

    @property
    def jet_pumps(self):
        return self.relays.is_active(TubRelays.jet_pumps.value)

    @jet_pumps.setter
    def jet_pumps(self, value):
        return self.relays.set_active(TubRelays.jet_pumps.value, value)

    @property
    def lights(self):
        return self.relays.is_active(TubRelays.lights.value)

    @lights.setter
    def lights(self, value):
        return self.relays.set_active(TubRelays.lights.value, value)
