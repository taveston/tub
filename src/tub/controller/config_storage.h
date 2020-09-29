#pragma once
#include "tub/hardware/unipi.h"
#include "controller_config.h"

namespace tub {
	struct config_storage {
		virtual void write(const controller_config& config) = 0;
		virtual controller_config read() = 0;
		virtual ~config_storage() = default;
	};

	class unipi_config_storage final : public config_storage {
	public:
		unipi_config_storage(hardware::unipi& device);

		virtual void write(const controller_config& config) override;
		virtual controller_config read() override;

	private:
		hardware::unipi* device;
	};
}
