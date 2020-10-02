import { endianness } from "os";
import { ObjectTypeSet, ObjectFlags } from "./utils.js";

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

const writeShort = endianness() == "LE"
	? (buffer, value, offset) => buffer.writeInt16LE(value, offset)
	: (buffer, value, offset) => buffer.writeInt16BE(value, offset)

const writeFloat = endianness() == "LE"
	? (buffer, value, offset) => buffer.writeFloatLE(value, offset)
	: (buffer, value, offset) => buffer.writeFloatBE(value, offset);

const writeInt = endianness() == "LE"
	? (buffer, value, offset) => buffer.writeInt32LE(value, offset)
	: (buffer, value, offset) => buffer.writeInt32BE(value, offset);

export class ObjectWriter {
	constructor(write) {
		this.writeBuffer = write;
	}

	writeCommand(command, objects) {
		command = Commands[command];
		if (!command) {
			throw Error("unknown command");
		}

		const buf = Buffer.alloc(4);
		writeShort(buf, command, 0);
		writeShort(buf, (new ObjectTypeSet(objects)).flags, 2);
		this.writeBuffer(buf);
	}

	writeConfig(config) {
		const buffer = Buffer.alloc(14);
		let offset = 0;

		offset = writeInt(buffer, config.controlTimeout || 0, offset);
		offset = writeInt(buffer, config.currentSetpoint || 0, offset);

		for (let i = 0; i < 4; ++i) {
			if (!config.setpoints || i < config.setpoints.length) {
				offset = writeFloat(buffer, config.setpoints[i] || 0, offset);
			} else {
				offset = writeFloat(buffer, 0, offset);
			}
		}

		for (let i = 0; i < 4; ++i) {
			if (config.filtrationSchedule && i < config.filtrationSchedule.length) {
				offset = writeInt(buffer, config.filtrationSchedule[i].startTime || 0, offset);
				offset = writeInt(buffer, config.filtrationSchedule[i].duration || 0, offset);
			} else {
				offset = writeInt(buffer, 0, offset);
				offset = writeInt(buffer, 0, offset);
			}
		}

		this.writeBuffer(buffer);
	}

	writeControls(object) {
		const buf = Buffer.alloc(4);
		writeShort(buf, PumpSpeed[object.flow] || 0, 0);
		writeShort(buf, PumpSpeed[object.flow] || 0, 2);
		this.writeBuffer(buf);
	}
}

const readShort = endianness() == "LE"
	? (buffer, offset) => buffer.readInt16LE(offset)
	: (buffer, offset) => buffer.readInt16BE(offset)

function decodeResponseCode(result) {
	switch (result) {
		case 0: "ok";
		case -1: "error";
		case -2: "bad_param";
		default: "unknown";
	}
}

function enumName(enumType, value) {
	for (const [ name, value ] of Object.entries(enumType)) {
		if (type === value) {
			return name;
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
	constructor(read) {
		this.read = read;
	}

	async readResponse() {
		const buffer = await this.read(4);
		return {
			result: decodeResponseCode(readShort(buffer, 0)),
			objectType: decodeObjectType(readShort(buffer, 2))
		};
	}

	async readControls() {
		const buffer = await this.read(4);
		return {
			flow: decodePumpSpeed(readShort(buffer, 0)),
			jets: decodePumpSpeed(readShort(buffer, 2))
		};
	}
}
