import pigpio

MCP23008_IODIR = 0x00
MCP23008_GPIO = 0x09

class RelayController(object):
    def __init__(self, bus, address):
        self.bus = bus
        self.device = bus.i2c_open(1, address)
        self.bus.i2c_write_byte_data(self.device, MCP23008_IODIR, 0x00)

    def read_flags(self):
        return self.bus.i2c_read_byte_data(self.device, MCP23008_GPIO)

    def write_flags(self, value):
        self.bus.i2c_write_byte_data(self.device, MCP23008_GPIO, value)

    def activate(self, index):
        self.write_flags(self.read_flags() | (1 << index))

    def deactivate(self, index):
        self.write_flags(self.read_flags() & ~(1 << index))

    def set_active(self, index, active):
        flag = 1 << index
        value = self.read_flags()
        self.write_flags((value | flag) if active else (value & ~flag))

    def is_active(self, index):
        return (self.read_flags() >> index) & 1 == 1

class CirculationSpeed(Enum):
    low = 0
    high = 1

class TubRelays(Enum):
    heater = 1
    circulation_pump = 2
    circulation_fast = 3
    jet_pumps = 4

class Tub(object):
    def __init__(self, gpio):
        self.gpio = pigpio.pi()
        self.relays = RelayController(self.gpio, 0x20)
        self.temperature = 20

    @property
    def has_flow(self):
        return True

    # @property
    # def temperature(self):
    #     return 20

    @property
    def heater(self):
        return self.relays.is_active(TubRelays.heater)

    @heater.setter
    def heater(self, value):
        return self.relays.set_active(TubRelays.heater, True)

    @property
    def circulation_pump(self):
        return self.relays.is_active(TubRelays.circulation_pump)

    @circulation_pump.setter
    def circulation_pump(self, value):
        return self.relays.set_active(TubRelays.circulation_pump, True)

    @property
    def circulation_speed(self):
        if self.relays.is_active(TubRelays.circulation_fast):
            return CirculationSpeed.high
        else:
            return CirculationSpeed.low

    @circulation_speed.setter
    def circulation_speed(self, value):
        return self.relays.set_active(TubRelays.circulation_speed, value == CirculationSpeed.high)

    @property
    def jet_pumps(self):
        return self.relays.is_active(TubRelays.jet_pumps)

    @jet_pumps.setter
    def jet_pumps(self, value):
        return self.relays.set_active(TubRelays.jet_pumps, value)

class CirculationMode(Enum):
    off = 0
    slow = 1
    fast = 2

class TubController():
    def __init__(self, gpio = pigpio.pi()):
        self.tub = Tub(gpio)
        self.setpoint = 38
        self.heat_enabled = False
        self.jet_pumps = False
        self.circulation_mode = CirculationMode.off

    @property
    def heat_required(self):
        return self.heat_enabled and self.tub.temperature < self.setpoint

    def update_states():
        self.tub.heater = self.heat_required and self.tub.has_flow

        self.tub.circulation_pump = self.heat_required or self.circulation_mode != ManualCirculationMode.off

        if self.circulation_mode == ManualCirculationMode.high:
            self.tub.circulation_speed = CirculationSpeed.high
        else:
            self.tub.circulation_speed = CirculationSpeed.low

        self.tub.jet_pumps = self.jet_pumps

