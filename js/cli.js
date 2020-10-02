#!/usr/bin/env node
import yargs from "yargs";
import { ObjectTypeSet } from "./utils.js";
import { TubClient } from "./client.js";
import watch from "./watch.js";

function outputResults(results, backtrack = 0) {
	const string = JSON.stringify(results, null, "\t");
	if (lines) {
		console.log(`\x1b[${lines}F\x1b[0J${string}`);
	} else {
		console.log(string);
	}

	return [...string].reduce((count, char) => char === '\n' ? count + 1 : count, 1);
}

yargs(process.argv.slice(2))
    .command(
        "get [objects..]",
        "Retrieve service data.",
        (yargs) => {
            yargs.positional("objects", {
                describe: "Objects to fetch.",
                type: "string",
                choices: [...ObjectTypeSet.all(), "all"],
                default: "all"
            });
			yargs.option("w", {
				describe: "Continue to monitor for changes until enter is pressed.",
				alias: "watch",
				type: "boolean"
			});
        },
        async (argv) => {
			const query = argv.objects.includes("all") ? ObjectTypeSet.all() : new ObjectTypeSet(argv.objects);
			let watch = argv.watch;

			// command line input will terminate a watch
			process.stdin.once("readable", () => watch = false);

			const client = new TubClient();
			await client.query(query, argv.watch);

			const results = {};
			const recieved = new ObjectTypeSet();
			let backtrack = 0;

			do {
				const { type, data} = await client.recieve();
				results[type] = data;
				recieved.add(type);

				backtrack = outputResults(results, backtrack);
			}
			while (watch || !recieved.equalTo(query));
        }
	)
    .command(
		"control <pump> <mode>",
        "Set pump state",
        (yargs) => {
            yargs.positional("pump", {
                describe: "Pump to control.",
                type: "string",
                choices: ["flow", "jet"],
            });
			yargs.positional("mode", {
				describe: "The pump mode",
				choices: ["off", "on", "slow"]
			});
        },
		async (argv) => {
			const client = new TubClient();
			await client.query("controls");
			let controls = await client.recieve("controls").data;
			controls[argv.pump] = argv.mode;
			controls = await client.control(controls);
			console.log(JSON.toString(controls));
		}
	)
    .help()
    .strict()
    .argv;
