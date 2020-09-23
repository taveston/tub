import { TubApiClient } from "../../api/tub";

export default async (request, response) => {
	const client = new TubApiClient();
	try {
		switch (request.method) {
			case "GET":
				const data = await client.fetchOutputs();
				response.status(200).send(data);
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
