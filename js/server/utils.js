const { endianness } = require("os");
const { once } = require("events");

const ObjectFlags = Object.freeze({
	none: 0x0000,
	config: 0x0001,
	controls: 0x0002,
	input: 0x0004,
	output: 0x0008,
	timers: 0x0010,
});

class ObjectTypeSet {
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

class BinaryReaderBase {
	constructor(stream) {
		this.stream = stream;
	}

	async read(bytes) {
		if (this.stream.readableEnded) {
			throw new EndOfStreamError();
		}

		let data = null;
		while (data == null) {
			data = this.stream.read(bytes);
			if (data == null) {
				await once(this.stream, "readable");
			}
		}

		if (data.length < bytes) {
			throw new EndOfStreamError();
		}

		return data;
	}
}

class BinaryReaderLE extends BinaryReaderBase {
	readInt16() {
		return this.read(2).then(buf => buf.readInt16LE());
	}

	readUInt16() {
		return this.read(2).then(buf => buf.readUInt16LE());
	}

	readFloat() {
		return this.read(4).then(buf => buf.readFloatLE());
	}

	readInt32() {
		return this.read(4).then(buf => buf.readInt32LE());
	}

	readUInt32() {
		return this.read(4).then(buf => buf.readUInt32LE());
	}
}

class BinaryReaderBE extends BinaryReaderBase {
	constructor(socket) {
		super(socket);
		throw Error("not implmented");
	}
}

class BinaryWriterLE {
	constructor(stream) {
		this.stream = stream;
		this.buffer = Buffer.alloc(8);
		this.offset = 0;
	}

	reserve(bytes) {
		let bufferLength = this.buffer.length;
		if (this.offset + bytes > bufferLength) {
			do {
				bufferLength *= 2;
			}
			while (this.offset + bytes > bufferLength);

			this.buffer = Buffer.concat([this.buffer], bufferLength);
		}
	}

	flush() {
		// console.log("send " + this.buffer.slice(0, this.offset).toString("hex"));
		this.stream.write(this.buffer.slice(0, this.offset));
		this.offset = 0;
	}

	writeInt16(value) {
		this.reserve(2);
		this.offset = this.buffer.writeInt16LE(value, this.offset);
	}

	writeUInt16(value) {
		this.reserve(2);
		this.offset = this.buffer.writeUInt16LE(value, this.offset);
	}

	writeFloat(value) {
		this.reserve(4);
		this.offset = this.buffer.writeFloatLE(value, this.offset);
	}

	writeInt32(value) {
		this.reserve(4);
		this.offset = this.buffer.writeInt32LE(value, this.offset);
	}

	writeUInt32(value) {
		this.reserve(4);
		this.offset = this.buffer.writeUInt32LE(value, this.offset);
	}
}

class BinaryWriterBE {
	constructor() {
		throw Error("not implmented");
	}
}

module.exports = {
	ObjectFlags,
	ObjectTypeSet,
	BinaryReader: endianness() == "LE" ? BinaryReaderLE : BinaryReaderBE,
	BinaryWriter: endianness() == "LE" ? BinaryWriterLE : BinaryWriterBE
};
