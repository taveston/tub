
class ObjectWriter {
	constructor(write) {
	}

	writeCommand(command, objects) {
	}
}

class ObjectReader {
	// Constructs an ObjectReader from a `read` callback: an async function that takes a byte count
	// and returns a buffer containing the requested number of bytes.
	constructor(read) {
		this.read = read;
	}

	recieveHeader() {
		this.read(4);
	}

	recieveControls() {
	}
}

class AsyncPipe {
	constructor() {
		this.pending = [];
		this.buffer = Buffer.alloc(0);
	}

	read(bytes) {
		return new Promise((resolve, reject) => {
			this.pending.push({ bytes, resolve, reject });
			this.write();
		});
	}

	write(data) {
		if (data != null && data.length > 0) {
			this.buffer = Buffer.concat([ this.buffer, data ]);
		}

		while (this.pending.length > 0 && this.pending[0].bytes >= this.buffer.length) {
			const request = this.pending.shift();
			request.resolve(this.buffer.slice(0, request.bytes));
			this.buffer = this.buffer.slice(request.bytes);
		}
	}

	close() {
		this.pending.forEach(next => next.reject(Error("pipe closed")))
	}
}


const ObjectFlags = Object.freeze({
	none: NO_OBJECT,
	config: CONFIG_OBJECT,
	controls: CONTROLS_OBJECT,
	input: INPUT_OBJECT,
	output: OUTPUT_OBJECT;
	timers: TIMERS_OBJECT
});

class ObjectTypeSet {
	constructor(value) {
		if (typeof value === "string") {
			this.flags = ObjectFlags[value] || ObjectFlags.none;
		}
		else if (value instanceof ObjectTypeSet) {
			this.flags = objects.flags;
		}
		else {
			this.flags = ObjectFlags.none;
			for (const object of value) {
				this.flags |= ObjectFlags[value] || ObjectFlags.none;
			}
		}
	}

	empty() {
		return this.flags === ObjectFlags.none;
	}

	contains(value) {
		return ObjectFlags.none !== (this.flags & (new ObjectTypeSet(value)).flags);
	}

	add(value) {
		this.flags | = (new ObjectTypeSet(value)).flags;
	}

	equalTo(value) {
		return this.flags === (new ObjectTypeSet(value)).flags;
	}

	*[Symbol.iterator](){
		for (const [name, value] of Object.entries(ObjectFlags)) {
			if (this.flags & value) {
				yield name;
			}
		}
	}
}

class TubClient {
	// TODO: prevent unresolved commands
	constructor() {
		this.socket = createConnection({ path: SOCKET_NAME });

		const pipe = new AsyncPipe();

		this.socket
			.on("data", (data) => pipe.write(data));
			.on("error", () => { });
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

	close() {
		this.socket.close();
		this.pipe.close();
	}

	configure(config) {
		// TODO: wait until ready
		this.writer.writeCommand("write", config);
		this.writer.writeConfig(config);
		await result = this.recieve();

		if (result.type != "config") {
			throw Error("unexpected object (" + result.type + ")");
		}

		return result.data;
	}

	control(object) {
		this.writer.writeCommand("write", object);
		this.writer.writeControls(object);
		await result = this.recieve();

		if (result.type != "controls") {
			throw Error("unexpected object (" + result.type + ")");
		}

		return result.data;
	}

	query(types, watch = false) {
		this.writer.writeCommand("get", types);
	}

	recieve() {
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


class TubWatcher {
	constructor() {
		this.client = null;
		this.subscribers = {};
		this.subscriberCount = 0;
		this.objects = new ObjectTypeSet();
	}

	subscriberRemoved() {
		if (!this.objects.empty()) {
			const query = new ObjectTypeSet();
			for (const { types } of Object.values(this.subscribers)) {
				query.add(types);
			}

			if (!query.equalTo(this.objects)) {
				this.objects = query;

				if (this.objects.empty()) {
					this.client.close();
					this.client = null;
				} else {
					this.client.query(this.objects);
				}
			}
		}
	}

	subscriberAdded({ types }) {
		if (!this.objects.contains(types)) {
			this.objects.add(types);

			if (this.client == null) {
				this.client = new TubClient();
				this.client.query(this.objects);

				const recieveNext = this.client.recieve().then(object => {
					for (const { types, notify } of Object.values(this.subscribers)) {
						if (types.contains(object.type)) {
							subscription.notify(object);
						}
					}
					recieveNext();
				});

				recieveNext();
			} else {
				this.client.query(this.objects);
			}
		}
	}

	query(types, notify) {
		if (!(types instanceof ObjectTypeSet)) {
			types = new ObjectTypeSet(types);
		}

		if (types.empty()) {
			return () => {};
		}

		const subscriber = { id: Symbol(), notify, types };

		this.subscribers[suscriber.id] = subscriber;
		this.subscriberCount++;
		this.subscriberAdded(subscriber);

		return () => {
			delete this.subscribers[subscriber.id];
			this.subscriberRemoved(subscriber);
		};
	}
}


import { endianness } from "os";
import { createConnection } from "net";

export const SOCKET_NAME = "/run/tub.socket";

export const NO_OBJECT = 0X0000;
export const CONFIG_OBJECT = 0x0001;
export const CONTROLS_OBJECT = 0x0002;
export const INPUT_OBJECT = 0x0004;
export const OUTPUT_OBJECT = 0x0008;
export const TIMERS_OBJECT = 0x0010;
export const WATCH_MODE = 0X8000;

export const CMD_SHUTDOWN = 1;
export const CMD_READ = 2;
export const CMD_WRITE = 3;

function transmitCommand(socket, command, object = NO_OBJECT) {
	const buffer = Buffer.alloc(4);
	let offset = 0;
	offset = writeShort(buffer, command, offset);
	offset = writeShort(buffer, object, offset);
	socket.write(buffer);
}

function transmitConfig(socket, config) {
}

const writeShort = endianness() == "LE"
	? (buffer, value, offset) => buffer.writeInt16LE(value, offset)
	: (buffer, value, offset) => buffer.writeInt16BE(value, offset)

const readShort = endianness() == "LE"
	? (buffer, offset) => buffer.readInt16LE(offset)
	: (buffer, offset) => buffer.readInt16BE(offset)


let socket = null;
let watching = NO_OBJECT;
let subscriptions = {};
let currentState = {
	CONFIG_OBJECT: null,
	CONTROLS_OBJECT: null,
	INPUT_OBJECT: null,
	OUTPUT_OBJECT: null,
	TIMERS_OBJECT: null,
};

function objectLength(objectType) {
	switch (objectType) {
		case CONFIG_OBJECT:
		case CONTROLS_OBJECT:
		case INPUT_OBJECT:
		case OUTPUT_OBJECT:
		case TIMERS_OBJECT:
		case NO_OBJECT:
			return null;

		default:
			console.log("unexpected object type");
			throw Error("unexpected object type");
	}
}

function establishConnection() {
	console.log("establishing connection to tubd service");

	let buffer = Buffer.alloc(0);
	let incomingObject = null;
	let expectedBytes = 4;

	socket = createConnection({ path: SOCKET_NAME });

	socket.on("ready", () => { sendQuery() });
	socket.on("data", (data) => {
		buffer = Buffer.concat([ buffer, data ]);

		if (buffer.length >= expectedBytes) {
			if (incoming == null) {
				const resultCode = readShort(0);
				if (resultCode !== 0) {
					console.log("command error (" + resultCode + ")");
					establishConnection();
				}

				incomingObject = readShort(2);
				expectedBytes = sizeOfObject(incomingObject) || 4;
			} else {
				state[incomingObject] = decodeObject(buffer);
			}

			buffer = buffer.slice(expectedBytes);
		}
	});

	socket.on("end", () => {
		console.log("connection terminated by server");
		establishConnection();
	});
	socket.on("error", (error) => {
		console.log("error on tubd socket (" + error.toString() + ")");
	});
	socket.on("close", () => {
		console.log("tubd connection closed");
		socket.destroy();
	});
}

function closeConnection() {
	if (socket != null) {
		socket.close();
		socket = null;
	}
}

function sendQuery() {
	if (watching === NO_OBJECT) {
		closeConnection();
	} else if (socket == null) {
		establishConnection();
	} else {
		const buffer = Buffer.alloc(4);
		writeShort(buffer, CMD_READ, 0);
		writeShort(buffer, watching | WATCH_MODE, 2);
		socket.write(buffer);
	}
}

function updateQuery() {
	const current = watching;
	watching = Object.values(subscriptions).reduce((query, next) => query | next, NO_OBJECT);
	if (current != watching) {
		sendQuery();
	}
}

function addToQuery(objects) {
	const newQuery = objects | watching;
	if (newQuery != watching) {
		watching = objects;
		sendQuery();
	}
}

function subscribe(objects) {
	addToQuery(objects);

	const id = Symbol();
	subscriptions[id] = objects;
	return () => {
		delete subscriptions[id];
		updateQuery();
	};
}
