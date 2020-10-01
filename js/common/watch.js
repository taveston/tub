import { ObjectTypeSet } from "./utils"

let subscribers = {};
let client = null;
let query = new ObjectTypeSet();

function destroyClient() {
	const deadClient = client;
	client = null;

	// Note: this will cause an error to be logged because there is always a pending recv
	client.close();
}

function createClient() {
	console.log("Creating service client");
	client = new TubClient();
	client.query(query).then(recieveNext).catch(clientError);
}

function clientError() {
	if (!query.empty()) {
		console.log("Service client error.");

		// TODO: consider pausing before reconnecting
		createClient();
	}
}

function recieveNext() {
	return client.recieve().then(object => {
		for (const { types, notify } of Object.values(subscribers)) {
			if (types.contains(object.type)) {
				subscription.notify(object);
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
			client.query(query).catch(clientError);
		}
	}
}

function subscriberRemoved() {
	if (!query.empty()) {
		const newQuery = new ObjectTypeSet();
		for (const { types } of Object.values(subscribers)) {
			newQuery.add(types);
		}

		if (!newQuery.equalTo(query)) {
			query = newQuery;

			if (query.empty()) {
				destroyClient();
			} else {
				client.query(query).catch(clientError);
			}
		}
	}
}

export function watch(types, notify) {
	if (!(types instanceof ObjectTypeSet)) {
		types = new ObjectTypeSet(types);
	}

	if (types.empty()) {
		// subscribing to nothing has no effects
		return () => {};
	}

	const subscriber = { id: Symbol(), notify, types };
	subscribers[suscriber.id] = subscriber;
	subscriberAdded(subscriber);

	return () => {
		delete subscribers[subscriber.id];
		subscriberRemoved(subscriber);
	};
}
