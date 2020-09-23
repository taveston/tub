import { TubApiClient } from "../../api/tub";

export default async (request, response) => {
	const client = new TubApiClient();
	try {
		switch (request.method) {
			case "GET":
				const data = await client.fetchConfiguration();
				response.status(200).send(data);
				break;

			case "PUT":
			case "POST":
				await client.configure(request.body);
				break;

			default:
				response.status(405).end();
				break;
		}
	}
	catch (error) {
		console.error(error.toString());
		response.status(500).end();;
	}
};
