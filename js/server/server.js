const express = require("express");
const IoServer = require("socket.io");
const next = require("next");
const { createServer } = require("http");
const { TubClient } = require("./service-client");

const dev = process.env.NODE_ENV !== 'production';
const port = parseInt(process.env.PORT, 10) || 3000;

const app = express();
const server = createServer(app);
const nextApp = next({ dev });
const nextHandler = nextApp.getRequestHandler();
const io = new IoServer(server, { perMessageDeflate: false });

const CANCELED = Symbol();

function cancelToken() {
    let cancel = null;
    return [
        new Promise((resolve) => {
			cancel = () => {
				console.log("cancelling read");
				resolve(CANCELED);
			};
		}),
        cancel
    ];
};

function modifyQuery(client, objects, cancelled, emit, reject) {
    if (client == null) {
        const recieveLoop = async () => {
            let result;
            do {
                result = await Promise.race([ client.recieve(), cancelled ]);
                if (result !== CANCELED) {
                    emit(result.type, result.data);
                }
            } while (result !== CANCELED);
        };

        client = new TubClient();
		client.query(objects, true).then(() => recieveLoop(), reject);
    } else {
        client.query(objects, true).catch(reject);
    }

    return client;
}

io.on("connection", (socket) => {
    let readClient = null;
    let [ cancelled, cancelRead ] = cancelToken();

    console.log("client connected");

    socket.on("query", (objects) => {
        readClient = modifyQuery(
            readClient,
            objects,
            cancelled,
			(type, data) => socket.emit("update", type, data),
			(error) => {
				console.error("service connection error");
				socket.emit("service-error");
			}
        );
    });

    socket.on("configure", async (config) => {
		console.log("configure message recieved");
        const writeClient = new TubClient();
        await writeClient.configure(config);
        writeClient.close();
    });

    socket.on("control", async controls => {
		console.log("control message recieved");
        const writeClient = new TubClient();
        await writeClient.control(controls);
        writeClient.close();
    });

    socket.on("disconnect", () => {
        if (readClient != null) {
            cancelRead();
            readClient.close();
            console.log("client disconnected");
        }
    });
});

nextApp.prepare().then(() => {
    app.get('*', (req, res) => nextHandler(req, res));

    server.listen(port, err => {
        if (err) {
            throw err;
        }

        console.log(`> Ready on http://localhost:${port}`);
    });
});
