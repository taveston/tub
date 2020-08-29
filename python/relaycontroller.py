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
