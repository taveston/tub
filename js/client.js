import { createConnection } from "net";
import { AsyncPipe, PipeClosedError } from "./utils.js";
import { ObjectReader, ObjectWriter } from "./serialisers.js";

const SOCKET_NAME = "/run/tub.socket";

export class ConnectError extends Error {
    constructor(message) {
        super(message);
        this.name = "ConnectError";
    }
}

export class DisconnectError extends Error {
    constructor(message) {
        super(message);
        this.name = "DisconnectError";
    }
}

export class TubClient {
	// TODO: prevent unresolved commands
	constructor(socketName = SOCKET_NAME) {
		this.ready = false;
		this.socket = createConnection({ path: socketName });

		const pipe = new AsyncPipe();

		this.socket
			.on("data", (data) => pipe.write(data))
			.on("ready", () => this.ready = true)
			.on("end", () => {
				console.log("connection terminated by server");
			})
			.on("error", (error) => {
				console.log("error on tubd socket (" + error.toString() + ")");
			})
			.on("close", () => {
				console.log("tubd connection closed");
				pipe.close();
				this.socket.destroy();
			});

		this.reader = new ObjectReader(pipe.read);
		this.writer = new ObjectWriter(data => {
			console.log("transmit: " + data.toString("hex"));
			this.socket.write(data);
		});
	}

	async whenReady() {
		if (!this.ready) {
			await new Promise((resolve, fail) => {
				this.socket.once("ready", resolve);
				this.socket.once("close", () => fail(new ConnectError("socket closed before ready")));
			});
		}
	}

	async configure(config) {
		await this.whenReady();

		this.writer.writeCommand("write", config);
		this.writer.writeConfig(config);
		const result = await this.recieve();

		if (result.type != "config") {
			throw Error("unexpected object (" + result.type + ")");
		}

		return result.data;
	}

	async control(object) {
		await this.whenReady();

		this.writer.writeCommand("write", object);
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

		console.log("Sending query: " + JSON.stringify([...types]));
		this.writer.writeCommand("read", types);
	}

	async recieve() {
		await this.whenReady();

		try {
			const header = await this.reader.readResponse();
			if (header.result !== "ok") {
				throw Error("service responsed with error (" + header.result + ")");
			}

			console.log("server responded: " + JSON.stringify(header));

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
		} catch (e) {
			if (e instanceof PipeClosedError) throw new DisconnectError();
		}
	}
}

