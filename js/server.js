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
        new Promise((resolve) => cancel = resolve).then(CANCELED),
        cancel
    ];
};

function modifyQuery(client, objects, canceled, emit) {
    if (client == null) {
        const recieveLoop = async () => {
            let result;
            do {
                const result = await Promise.race([ client.recieve(), canceled ]);
                if (result !== CANCELED) {
                    emit(result.type, result.data);
                }
            } while (result !== CANCELED);
        };

        client = new TubClient();
        client.query(objects);
        recieveLoop();
    } else {
        client.query(objects);
    }

    return client;
}

io.on("connection", socket => {
    let readClient = null;
    let [ canceled, cancelRead ] = cancelToken();

    console.log("client connected");

    socket.on("query", (objects) => {
        readClient = modifyQuery(
            readClient,
            objects,
            cancelled,
            (type, data) => socket.emit("update", type, data)
        );
    });

    socket.on("configure", async (config) => {
        const writeClient = new TubClient();
        await writeClient.configure(config);
        writeClient.close();
    });

    socket.on("control", async controls => {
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
