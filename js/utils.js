export const ObjectFlags = Object.freeze({
	none: 0x0000,
	config: 0x0001,
	controls: 0x0002,
	input: 0x0004,
	output: 0x0008,
	timers: 0x0010,
});

export class PipeClosedError extends Error {
    constructor(message = "Reading from closed pipe") {
        super(message);
        this.name = "PipeClosedError";
    }
};

export class ObjectTypeSet {
    static all() {
        return new ObjectTypeSet([ "config", "controls", "input", "output", "timers" ]);
    }

	constructor(value) {
        this.flags = ObjectFlags.none;
		if (typeof value === "string") {
			this.flags = ObjectFlags[value] || ObjectFlags.none;
		}
		else if (value instanceof ObjectTypeSet) {
			this.flags = value.flags;
		}
        else if (value != null) {
			for (const type of value) {
				this.flags |= (ObjectFlags[type] || ObjectFlags.none);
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
		this.flags |= (new ObjectTypeSet(value)).flags;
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

export class AsyncPipe {
	constructor() {
		this.pending = [];
		this.buffer = Buffer.alloc(0);
	}

	read(bytes) {
		console.log(`requesting ${bytes} bytes`);
		return new Promise((resolve, reject) => {
			this.pending.push({ bytes, resolve, reject });
			this.write();
		});
	}

	write(data) {
		if (data != null && data.length > 0) {
			this.buffer = Buffer.concat([ this.buffer, data ]);
		}

		console.log(`adding ${data.length} bytes to buffer`);

		while (this.pending.length > 0 && this.pending[0].bytes >= this.buffer.length) {
			console.log(`satisfying request for ${pending.bytes} bytes`);
			const request = this.pending.shift();
			request.resolve(this.buffer.slice(0, request.bytes));
			this.buffer = this.buffer.slice(request.bytes);
		}
	}

	close() {
		this.pending.forEach(next => next.reject(Error("pipe closed")))
	}
}
