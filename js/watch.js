import { ObjectTypeSet } from "./utils.js"
import { EndOfStreamError } from "./serialisers.js"
import { ConnectError, TubClient } from "./client.js"

const subscribers = new Map();
let reconnecting = false;
let client = null;
let query = new ObjectTypeSet();

function destroyClient() {
    if (client != null) {
        const deadClient = client;
        client = null;

        // Note: this always cause an error because there is always a pending recv
        deadClient.close();
    }
}

function createClient() {
	client = new TubClient();
	client.query(query, true).then(recieveNext).catch(clientError);
}

function clientError(error) {
	if (!query.empty()) {
        if (error instanceof ConnectError) {
            console.error("Connection failure");
        } else if (error instanceof EndOfStreamError) {
            console.log("Connection closed");
        } else {
			console.error("Unhandled IPC error: " + error.toString());
			throw error;
		}

        destroyClient();

        if (!reconnecting) {
            reconnecting = true;
            setTimeout(() => {
                if (client == null) {
                    createClient();
                }
                reconnecting = false;
            }, 1000);
        }
	}
}

function recieveNext() {
	return client.recieve().then(object => {
		for (const { types, notify } of subscribers.values()) {
			if (types.contains(object.type)) {
				notify(object);
			}
		}

		return recieveNext();
	})
}

function subscriberAdded({ types }) {
	if (!query.contains(types)) {
		query.add(types);

		if (client == null) {
			createClient();
		} else {
			client.query(query, true).catch(clientError);
		}
	}
}

function subscriberRemoved() {
	if (!query.empty()) {
		const newQuery = new ObjectTypeSet();
		for (const { types } of subscribers.values()) {
			newQuery.add(types);
		}

		if (!newQuery.equalTo(query)) {
			query = newQuery;

			if (query.empty()) {
				destroyClient();
			} else {
				client.query(query, true).catch(clientError);
			}
		}
	}
}

export default function watch(types, notify) {
	if (!(types instanceof ObjectTypeSet)) {
		types = new ObjectTypeSet(types);
	}

	if (types.empty()) {
		// subscribing to nothing has no effects
		return () => {};
	}

	const subscriber = { id: Symbol(), notify, types };
	subscribers.set(subscriber.id, subscriber);
	subscriberAdded(subscriber);

	return () => {
		subscribers.delete(subscriber.id);
		subscriberRemoved(subscriber);
	};
}
