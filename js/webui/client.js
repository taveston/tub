import { createConnection } from "net";
import { endianness } from "os";

const SOCKET_NAME = "/run/tub.socket";
const REQUEST_MESSAGE_LENGTH = 23;
const RESPONSE_MESSAGE_LENGTH = 23;
const MAX_SETPOINTS = 4;
const MAX_FILTER_TIMES = 4;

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

const commandCode = (command) => {
	switch(comand) {
		case "shutdown": return 0;
		case "read": return 1;
		case "write": return 2;
		default: throw Error("invalid command: " + command);
	}
};

const objectCode = (value) => {
	switch(value) {
		case "config": return 1;
		case "controls": return 2;
		case "input": return 3;
		case "output": return 4;
		case "timers": return 5;
		default: return 0;
	}
};

const pumpSpeedCode = (value) => {
	switch (value) {
		case "off": return 0;
		case "normal": return 1;
		case "rapid": return 2;
		default: throw Error("invalid speed: " + value);
	}
};

const writeControls = (buffer, controls, offset = 0) => {
	offset = writeInt32(buffer, pumpSpeedCode(controls.flow), offset);
	offset = writeInt32(buffer, pumpSpeedCode(controls.jets), offset);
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
	offset = writeInt32(buffer, commandCode(request.command), offset);
	offset = writeInt32(buffer, objectCode(request.object), offset);

	if (request.command == "write") {
		if (request.object == "controls") {
			offset = writeConfig(buffer, request.data, offset);
		} else {
			offset = writeControls(buffer, request.data, offset);
		}
	}

	return offset;
}

const requestToBuffer = (request) => {
	const buffer = Buffer.alloc(REQUEST_MESSAGE_LENGTH);
	writeRequest(buffer, request);
	return buffer;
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

const responseFromBuffer = (buffer) => {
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

const sendMessage = (message) => new Promise((resolve, reject) => {
	const socket = createConnection(SOCKET_NAME, () => {
		socket.write(requestToBuffer(message));
	}); 
	socket.setTimeout(1000);

	let buffer = buffer.alloc(0);
	socket.on("data", (data) => {
		buffer = Buffer.concat([ buffer, data ]);

		if (buffer.length >= RESPONSE_MESSAGE_LENGTH) {
			const response = responseFromBuffer(buffer);
			socket.destroy();

			if (response.result != "ok") {
				reject(Error("request failed: " + response.result));
			}

			resolve(response);
		}
	});

	socket.on("timeout", () => {
		socket.destroy();
		reject(Error("socket timeout"));
	});
	socket.on("error", (error) => {
		reject(error);
	});
});

export default class Client {
	shutdownServer = async () => {
		await sendMessage({ "command": "shutdown" });
	};

	fetchConfiguration = async () =>
		(await sendMessage({ "command": "read", "object": "config" })).data;

	fetchControls = async () =>
		(await sendMessage({ "command": "read", "object": "controls" })).data;

	fetchInputs = async () =>
		await(sendMessage({ "command": "read", "object": "input" })).data;

	fetchOutputs = async () =>
		(await sendMessage({ "command": "read", "object": "output" })).data;

	fetchTimers = async () =>
		(await sendMessage({ "command": "read", "object": "timers" })).data;

	configure = async (config) => {
		const response = await sendMessage({
			"command": "write",
			"object": "config",
			"data": config
		});
		return response.data;
	}

	control = async (controls) => {
		const response = await sendMessage({
			"command": "write",
			"object": "controls",
			"data": controls
		});
		return response.data;
	}
};
