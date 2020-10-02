import { BinaryReader, BinaryWriter, ObjectTypeSet, ObjectFlags } from "./utils.js";

export class EndOfStreamError extends Error {
    constructor(message = "Data not availabe") {
        super(message);
        this.name = "EndOfStreamError";
    }
};

const Commands = Object.freeze({
	shutdown: 1,
	read: 2,
	write: 3
});

const PumpSpeed = Object.freeze({
	off: 0,
	normal: 1,
	rapid: 2
});

export class ObjectWriter {
	constructor(socket) {
		this.writer = new BinaryWriter(socket);
	}

	writeCommand(command, objects, watch) {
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
				this.writer.writeInt(config.filtrationSchedule[i].startTime || 0);
				this.writer.writeInt(config.filtrationSchedule[i].duration || 0);
			} else {
				this.writer.writeInt(0);
				this.writer.writeInt(0);
			}
		}

		this.writer.flush();
	}

	writeControls(object) {
		this.writer.writeInt16(PumpSpeed[object.flow] || 0);
		this.writer.writeInt16(PumpSpeed[object.flow] || 0);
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

export class ObjectReader {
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
			intakeTemperature: await this.reader.readFloat(),
			heaterTemperature: await this.reader.readFloat(),
			tempSensorVoltage: await this.reader.readFloat(),
			overheatSensorVoltage: await this.reader.readFloat(),
			flags: await this.reader.readUInt32()
		};
	}
}
