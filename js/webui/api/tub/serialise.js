import { endianness } from "os";
import { REQUEST_MESSAGE_LENGTH, MAX_SETPOINTS, MAX_FILTER_TIMES } from "./constants";

const writeFloat = (buffer, value, offset = 0) => {
	if (endianness() == "LE") {
		return buffer.writeFloatLE(value, offset);
	} else {
		return buffer.writeFloatBE(value, offset);
	}
};

const writeInt32 = (buffer, value, offset = 0) => {
	if (endianness() == "LE") {
		return buffer.writeInt32LE(value, offset);
	} else {
		return buffer.writeInt32BE(value, offset);
	}
};

const encodeCommand = (command) => {
	switch(comand) {
		case "shutdown": return 0;
		case "read": return 1;
		case "write": return 2;
		default: throw Error("invalid command: " + command);
	}
};

const encodeObjectType = (value) => {
	switch(value) {
		case "config": return 1;
		case "controls": return 2;
		case "input": return 3;
		case "output": return 4;
		case "timers": return 5;
		default: return 0;
	}
};

const encodePumpSpeed = (value) => {
	switch (value) {
		case "off": return 0;
		case "normal": return 1;
		case "rapid": return 2;
		default: throw Error("invalid speed: " + value);
	}
};

const writeControls = (buffer, controls, offset = 0) => {
	offset = writeInt32(buffer, encodePumpSpeed(controls.flow), offset);
	offset = writeInt32(buffer, encodePumpSpeed(controls.jets), offset);
	return offset;
};

const writeConfig = (buffer, config, offset = 0) => {
	offset = writeInt32(buffer, config.controlTimeout || 0, offset);
	offset = writeInt32(buffer, config.currentSetpoint || 0, offset);

	for (let i = 0; i < MAX_SETPOINTS; ++i) {
		if (!config.setpoints || i < config.setpoints.length) {
			offset = writeFloat(buffer, config.setpoints[i] || 0, offset);
		} else {
			offset = writeFloat(buffer, 0, offset);
		}
	}
	offset = writeInt32(buffer, config.setpoints ? config.setpoints.length : 0, offset);

	for (let i = 0; i < MAX_FILTER_TIMES; ++i) {
		if (config.filtrationSchedule && i < config.filtrationSchedule.length) {
			offset = writeInt32(buffer, config.filtrationSchedule[i].startTime || 0, offset);
			offset = writeInt32(buffer, config.filtrationSchedule[i].duration || 0, offset);
		} else {
			offset = writeInt32(buffer, 0, offset);
			offset = writeInt32(buffer, 0, offset);
		}
	}
	return writeInt32(buffer, config.filtrationSchedule ? config.filtrationSchedule.length : 0, offset);
};

const writeRequest = (buffer, request, offset = 0) => {
	offset = writeInt32(buffer, encodeCommand(request.command), offset);
	offset = writeInt32(buffer, encodeObjectType(request.object), offset);

	if (request.command == "write") {
		if (request.object == "controls") {
			offset = writeConfig(buffer, request.data, offset);
		} else {
			offset = writeControls(buffer, request.data, offset);
		}
	}

	return offset;
};

export const serialiseRequest = (request) => {
	const buffer = Buffer.alloc(REQUEST_MESSAGE_LENGTH);
	writeRequest(buffer, request);
	return buffer;
};
