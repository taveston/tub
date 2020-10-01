export const ObjectFlags = Object.freeze({
	none: 0x0000,
	config: 0x0001,
	controls: 0x0002,
	input: 0x0004,
	output: 0x0008,
	timers: 0x0010,
});

export class ObjectTypeSet {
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

export class AsyncPipe {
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
