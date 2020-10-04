const { createConnection } = require("net");
const { ObjectReader, ObjectWriter, EndOfStreamError } = require("./serialisers");

const SOCKET_NAME = "/run/tub.socket";

class ConnectError extends Error {
    constructor(message) {
        super(message);
        this.name = "ConnectError";
    }
}

class TubClient {
	// TODO: prevent unresolved commands
	constructor(socketName = SOCKET_NAME) {
		this.ready = false;
		this.socket = createConnection({ path: socketName });

		this.socket
			.on("ready", () => this.ready = true)
			.on("end", () => {
				console.error("connection terminated by server");
			})
			.on("error", (error) => {
				console.error("socket error (" + error.toString() + ")");
			})
			.on("close", () => {
				// console.log("connection closed");
				this.socket.destroy();
			});

		this.reader = new ObjectReader(this.socket);
		this.writer = new ObjectWriter(this.socket);
	}

	async whenReady() {
		if (!this.ready) {
			await new Promise((resolve, fail) => {
				this.socket.once("ready", resolve);
				this.socket.once("close", () => fail(new ConnectError("socket closed before ready")));
			});
		}
	}

	async shutdown() {
		await this.whenReady();
		this.writer.writeCommand("shutdown");
	}

	async configure(config) {
		await this.whenReady();

		this.writer.writeCommand("write", ["config"]);
		this.writer.writeConfig(config);
		const result = await this.recieve();

		if (result.type != "config") {
			throw Error("unexpected object (" + result.type + ")");
		}

		return result.data;
	}

	async control(object) {
		await this.whenReady();

		this.writer.writeCommand("write", ["controls"]);
		this.writer.writeControls(object);
		const result = await this.recieve();

		if (result.type != "controls") {
			throw Error("unexpected object (" + result.type + ")");
		}

		return result.data;
	}

	async close() {
		this.socket.destroy();
	}

	async query(types, watch = false) {
		await this.whenReady();

		this.writer.writeCommand("read", types, watch);
	}

	async recieve(expected) {
		await this.whenReady();

		const header = await this.reader.readResponse();
		if (header.result !== "ok") {
			throw Error("service responsed with error (" + header.result + ")");
		}

		if (expected && expected !== header.objectType) {
			throw Error("unexpected object type (" + header.objectType + ")");
		}

		switch (header.objectType) {
			case "config":
				return { type: "config", data: await this.reader.readConfig() };

			case "controls":
				return { type: "controls", data: await this.reader.readControls() };

			case "input":
				return { type: "input", data: await this.reader.readInput() };

			case "output":
				return { type: "output", data: await this.reader.readOutput() };

			case "timers":
				return { type: "timers", data: await this.reader.readTimers() };

			case "none":
				return null;

			default:
				throw Error("unexpected object (" + header.object + ")");
		}
	}
}

module.exports = {
	ConnectError,
	TubClient
};
