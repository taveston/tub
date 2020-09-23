import { endianness } from "os";
import { NEVER } from "./constants";

const readFloat = (buffer, offset = 0) => {
	if (endianness() == "LE") {
		return buffer.readFloatLE(offset);
	} else {
		return buffer.readFloatBE(offset);
	}
};

const readInt32 = (buffer, offset = 0) => {
	if (endianness() == "LE") {
		return buffer.readInt32LE(offset);
	} else {
		return buffer.readInt32BE(offset);
	}
};

const readTime = (buffer, offset = 0) => {
	const value = readInt32(buffer, offset);
	return value === NEVER ? null : value;
};

const decodeResultCode = (value) => {
	switch (value) {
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
		flags: readInt32(buffer, offset + 16)
	};
};

const readConfig = (buffer, offset = 0) => {
	const controlTimeout = readInt32(buffer, offset);
	const currentSetpoint = readInt32(buffer, offset += 4);

	const setpoints = [
		readFloat(buffer, offset += 4),
		readFloat(buffer, offset += 4),
		readFloat(buffer, offset += 4),
		readFloat(buffer, offset += 4)
	];
	setpoints.length = readInt32(buffer, offset += 4);

	const filtrationSchedule = [
		{ startTime: readInt32(buffer, offset += 4), duration: readInt32(buffer, offset += 4) },
		{ startTime: readInt32(buffer, offset += 4), duration: readInt32(buffer, offset += 4) },
		{ startTime: readInt32(buffer, offset += 4), duration: readInt32(buffer, offset += 4) },
		{ startTime: readInt32(buffer, offset += 4), duration: readInt32(buffer, offset += 4) }
	];
	filtrationSchedule.length = readInt32(buffer, offset += 4);

	return { controlTimeout, currentSetpoint, setpoints, filtrationSchedule };
};

const readOutput = (buffer, offset = 0) => {
	return {
		targetTemperature: readFloat(buffer, offset),
		faults: readInt32(buffer, offset += 4),
		flags: readInt32(buffer, offset += 8)
	};
};

const readTimers = (buffer, offset = 0) => {
	return {
		untilTimeout: readTime(buffer, offset),
		sinceFlowStarted: readTime(buffer, offset += 4),
		sinceFlowStarted: readTime(buffer, offset += 4),
		sinceFlowStopped: readTime(buffer, offset += 4),
		sinceHeaterActive: readTime(buffer, offset += 4),
		untilNextfiltrationCycle: readTime(buffer, offset += 4),
		nextCycleDuration: readInt32(buffer, offset += 4)
	};
};

const readData = (type, buffer, offset = 0) => {
	switch (type) {
		case "controls":
			return readControls(buffer, offset);

		case "input":
			return readInput(buffer, offset);

		case "config":
			return readConfig(buffer, offset);

		case "output":
			return readOutput(buffer, offset);

		case "timers":
			return readTimers(buffer, offset);

		default:
			return null;
	}

};

export const deserialiseResponse = (buffer) => {
	const result = decodeResultCode(readInt32(buffer, 0));
	const object = decodeObjectCode(readInt32(buffer, 4));
	return{ result, object, data: readData(object, buffer, 8) };
};
