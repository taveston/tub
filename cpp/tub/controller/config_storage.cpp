#include "config_storage.h"

using namespace tub;
using namespace tub::hardware;

unipi_config_storage::unipi_config_storage(unipi& device)
	: device(&device)
{
}

void unipi_config_storage::write(const controller_config& config)
{
	device->write_eeprom(0x00, reinterpret_cast<const uint8_t*>(&config), sizeof(config));
}

controller_config unipi_config_storage::read()
{
	controller_config result;
	device->read_eeprom(0x00, reinterpret_cast<uint8_t*>(&result), sizeof(result));
	return result;
}
