
import { createConnection } from "net";
import { AsyncPipe } from "./utils";
import { ObjectReader, ObjectWriter } from "./serialisers";

const SOCKET_NAME = "/run/tub.socket";

export class TubClient {
	// TODO: prevent unresolved commands
	constructor(socketName = SOCKET_NAME) {
		this.ready = false;
		this.socket = createConnection({ path: socketName });

		const pipe = new AsyncPipe();

		this.socket
			.on("data", (data) => pipe.write(data));
			.on("ready", () => this.ready = true);
			.on("end", () => {
				console.log("connection terminated by server");
			});
			.on("error", (error) => {
				console.log("error on tubd socket (" + error.toString() + ")");
			});
			.on("close", () => {
				console.log("tubd connection closed");
				pipe.close();
				this.socket.destroy();
			});

		this.reader = new ObjectReader(read);
		this.writer = new ObjectWriter(data => socket.write(data));
	}

	async whenReady() {
		if (!ready) {
			await new Promise((resolve, fail) => {
				this.socket.once("ready", resolve);
				this.socket.once("close", () => fail(Error("socket closed")));
			});
		}
	}

	async configure(config) {
		await this.whenReady();

		this.writer.writeCommand("write", config);
		this.writer.writeConfig(config);
		await result = this.recieve();

		if (result.type != "config") {
			throw Error("unexpected object (" + result.type + ")");
		}

		return result.data;
	}

	async control(object) {
		await this.whenReady();

		this.writer.writeCommand("write", object);
		this.writer.writeControls(object);
		await result = this.recieve();

		if (result.type != "controls") {
			throw Error("unexpected object (" + result.type + ")");
		}

		return result.data;
	}

	async close() {
		this.socket.close();
		this.pipe.close();
	}

	async query(types, watch = false) {
		await this.whenReady();

		this.writer.writeCommand("get", types);
	}

	async recieve() {
		await this.whenReady();

		const header = await this.reader.recieve();
		if (header.result !== "ok") {
			throw Error("service responsed with error (" + header.result + ")");
		}

		switch (header.objectType) {
			case "config":
				return { type: "config", data: await this.reader.readConfig(); };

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

