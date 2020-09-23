import { TubApiClient } from "../../api/tub";

export default async (request, response) => {
	const client = new TubApiClient();
	try {
		switch (request.method) {
			case "GET":
				const data = await client.fetchInputs();
				response.status(200).send(data);
				break;

			default:
				response.status(405).end();
				break;
		}
	}
	catch (error) {
		console.error(error.toString());
		console.error(error.stack);
		response.status(500).end();;
	}
};
