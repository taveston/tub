const { BinaryReader, BinaryWriter, ObjectTypeSet, ObjectFlags } = require("./utils");

const Faults = Object.freeze({
	no_flow: 0x01,
	flow_switch: 0x02,
	overheat: 0x04,
	critical_overheat: 0x08,
});

const InputFlags = Object.freeze({
	flow_detected: 0x01,
	heater_active: 0x02,
	jets_active: 0x04,
	flow_active_normal: 0x08,
	flow_active_rapid: 0x10,
	sensors_ready: 0x20,
});

const OutputFlags = Object.freeze({
	activate_heater: 0x01,
	activate_flow: 0x02,
	activate_rapid_flow: 0x04,
	activate_jets: 0x08,
	under_temperature: 0x10,
	filtration_cycle: 0x20,
});

const Commands = Object.freeze({
	shutdown: 1,
	read: 2,
	write: 3
});

const PumpSpeed = Object.freeze({
	off: 0,
	slow: 1,
	on: 2
});

class EndOfStreamError extends Error {
    constructor(message = "Data not availabe") {
        super(message);
        this.name = "EndOfStreamError";
    }
};

class ObjectWriter {
	constructor(socket) {
		this.writer = new BinaryWriter(socket);
	}

	writeCommand(command, objects = [], watch = false) {
		command = Commands[command];
		if (!command) {
			throw Error("unknown command");
		}

		let flags = (new ObjectTypeSet(objects)).flags;
		if (watch) {
			flags |= 0x8000;
		}

		this.writer.writeUInt16(command);
		this.writer.writeUInt16(flags);
		this.writer.flush();
	}

	writeConfig(config) {
		this.writer.writeInt32(config.controlTimeout || 0);
		this.writer.writeInt32(config.currentSetpoint || 0);

		for (let i = 0; i < 4; ++i) {
			if (!config.setpoints || i < config.setpoints.length) {
				this.writer.writeFloat(config.setpoints[i] || 0);
			} else {
				this.writer.writeFloat(0);
			}
		}

		for (let i = 0; i < 4; ++i) {
			if (config.filtrationSchedule && i < config.filtrationSchedule.length) {
				this.writer.writeInt32(config.filtrationSchedule[i].startTime || 0);
				this.writer.writeInt32(config.filtrationSchedule[i].duration || 0);
			} else {
				this.writer.writeInt32(0);
				this.writer.writeInt32(0);
			}
		}

		this.writer.flush();
	}

	writeControls(object) {
		this.writer.writeInt16(PumpSpeed[object.flow] || 0);
		this.writer.writeInt16(PumpSpeed[object.jets] || 0);
		this.writer.flush();
	}
}

function decodeResponseCode(result) {
	switch (result) {
		case 0: return "ok";
		case -1: return "error";
		case -2: return "bad_param";
		default: return "unknown";
	}
}

function enumName(enumType, value) {
	for (const [ entryName, entryValue ] of Object.entries(enumType)) {
		if (entryValue === value) {
			return entryName;
		}
	}

	return null;
}

function decodeObjectType(value) {
	return enumName(ObjectFlags, value) || "unknown";
}

function decodePumpSpeed(value) {
	return enumName(PumpSpeed, value) || "unknown";
}

function decodeFlags(enumType, value) {
	const results = [];
	for (const [ entryName, entryValue ] of Object.entries(enumType)) {
		if ((entryValue & value) !== 0) {
			results.push(entryName);
		}
	}
	return results;
}

class ObjectReader {
	// Constructs an ObjectReader from a `read` callback: an async function that takes a byte count
	// and returns a buffer containing the requested number of bytes.
	constructor(stream) {
		this.reader = new BinaryReader(stream);
	}

	async readResponse() {
		return {
			result: decodeResponseCode(await this.reader.readInt16()),
			objectType: decodeObjectType(await this.reader.readUInt16())
		};
	}

	async readControls() {
		return {
			flow: decodePumpSpeed(await this.reader.readInt16()),
			jets: decodePumpSpeed(await this.reader.readInt16())
		};
	}

	async readInput() {
		return {
			intakeTemperature: Number.parseFloat((await this.reader.readFloat()).toFixed(2)),
			heaterTemperature: Number.parseFloat((await this.reader.readFloat()).toFixed(2)),
			tempSensorVoltage: Number.parseFloat((await this.reader.readFloat()).toFixed(3)),
			overheatSensorVoltage: Number.parseFloat((await this.reader.readFloat()).toFixed(3)),
			flags: decodeFlags(InputFlags, await this.reader.readUInt32())
		};
	}

	async readOutput() {
		return {
			targetTemperature: await this.reader.readFloat(),
			faults: decodeFlags(Faults, await this.reader.readUInt32()),
			flags: decodeFlags(OutputFlags, await this.reader.readUInt32())
		};
	}

	async readTimers() {
		const nullable = (value, sentinal = 0x7FFFFFFF) => value === sentinal ? null : value;

		return {
			untilTimeout: nullable(await this.reader.readInt32()),
			sinceFlowStarted: nullable(await this.reader.readInt32()),
			sinceFlowStopped: nullable(await this.reader.readInt32()),
			sinceHeaterActive: nullable(await this.reader.readInt32()),
			untilNextFiltrationCycle: nullable(await this.reader.readInt32()),
			nextCycleDuration: nullable(await this.reader.readInt32())
		};
	}

	async readConfig() {
		const config = {
			controlTimeout: await this.reader.readInt32(),
			currentSetpoint: await this.reader.readInt32(),
			setpoints: [],
			filtrationSchedule: []
		};

		for (let i = 0; i < 4; ++i) {
			const value = await this.reader.readFloat();
			if (value != 0) {
				config.setpoints.push(value);
			}
		}

		for (let i = 0; i < 4; ++i) {
			const startTime = await this.reader.readInt32();
			const duration = await this.reader.readInt32();
			if (duration != 0) {
				config.filtrationSchedule.push({ startTime, duration });
			}
		}

		return config;
	}
}

module.exports = {
	EndOfStreamError,
	ObjectWriter,
	ObjectReader
};
