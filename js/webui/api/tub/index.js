import { createConnection } from "net";
import { SOCKET_NAME, RESPONSE_MESSAGE_LENGTH } from "./constants";
import { serialiseRequest } from "./serialise";
import { deserialiseResponse } from "./deserialise";

const sendMessage = (message) => new Promise((resolve, reject) => {
	const socket = createConnection(SOCKET_NAME, () => {
		socket.write(serialiseRequest(message));
	});
	socket.setTimeout(1000);

	let buffer = Buffer.alloc(0);
	socket.on("data", (data) => {
		buffer = Buffer.concat([ buffer, data ]);

		if (buffer.length >= RESPONSE_MESSAGE_LENGTH) {
			//console.log("server says:");
			//console.log(buffer.toString('hex'));
			const response = deserialiseResponse(buffer);
			//console.log("translation: " + JSON.stringify(response));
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

export class TubApiClient {
	shutdownServer = async () => {
		await sendMessage({ "command": "shutdown" });
	};

	fetchConfiguration = async () =>
		(await sendMessage({ "command": "read", "object": "config" })).data;

	fetchControls = async () =>
		(await sendMessage({ "command": "read", "object": "controls" })).data;

	fetchInputs = async () =>
		(await(sendMessage({ "command": "read", "object": "input" }))).data;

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
