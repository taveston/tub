import Client from "../../client";

export default async (request, response) => {
	const client = new Client();

	try {
		switch (request.method) {
			case "GET":
				const data = await client.fetchControls();
				response.status(200).send(data);
				break;

			case "PUT":
			case "POST":
				await client.configure(request.body);
				break;

			default:
				response.status(405).end();;
				break;
		}
	}
	catch (error) {
		console.error(error.toString());
		response.status(500).end();;
	}
};
