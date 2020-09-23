import { endianness } from "os";

const readFloat = (buffer, value, offset = 0) => {
	if (endianness() == "LE") {
		return buffer.readFloatLE(offset);
	} else {
		return buffer.readFloatBE(offset);
	}
};

const readInt32 = (buffer, value, offset = 0) => {
	if (endianness() == "LE") {
		return buffer.readInt32LE(offset);
	} else {
		return buffer.readInt32BE(offset);
	}
};

const decodeResultCode = (value) => {
	switch (resultCode) {
		case 0: return "ok";
		case -1: return "error";
		case -2: return "bad_param";
		default: return "unknown";
	}
};

const decodeObjectCode = (value) => {
	switch(value) {
		case 1: return "config";
		case 2: return "controls";
		case 3: return "input";
		case 4: return "output";
		case 5: return "timers";
		default: return "unknown";
	}
};

const decodePumpSpeed = (value) => {
	switch (value) {
		case 0: return "off";
		case 1: return "normal";
		case 2: return "rapid";
		default: return "unknown";
	}
};

const readControls = (buffer, offset = 0) => {
	return {
		flow: decodePumpSpeed(readInt32(buffer, offset)),
		jets: decodePumpSpeed(readInt32(buffer, offset + 4))
	};
};

const readInput = (buffer, offset = 0) => {
	return {
		intakeTemperature: readFloat(buffer, offset),
		heaterTemperature: readFloat(buffer, offset + 4),
		tempSensorVoltage: readFloat(buffer, offset + 8),
		overheatSensorVoltage: readFloat(buffer, offset + 12),
		flags: readInt(buffer, offset + 16)
	};
};

export const deserialiseResponse = (buffer) => {
	const response = {
		result: decodeResultCode(readInt32(buffer, 0)),
		object: decodeObjectCode(readInt32(buffer, 4))
	};

	switch (response.object) {
		case "controls":
			response.data = readControls(buffer, 8);
			break;

		case "input":
			response.data = readInput(buffer, 8);
			break;

		case "config":
		case "output":
		case "timers":
			response.data = undefined;
			break;
	}

	return response;
};
