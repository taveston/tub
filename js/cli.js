#!/usr/bin/env node
import yargs from "yargs";
import { ObjectTypeSet } from "./utils.js";
import watch from "./watch.js";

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
        (argv) => {
            let results = null;
            let lines = 0;

			const query = argv.objects.includes("all") ? ObjectTypeSet.all() : new ObjectTypeSet(argv.objects);

            const cancel = watch(query, (result) => {
                if (!results) {
                    results = {};
                }

                results[result.type] = result.data;

                if (lines) {
                    console.log(`\x1b[${lines}F`);
                }

                const string = JSON.stringify(results, null, "\t");
                console.log(string);

                lines = [...string].reduce((count, char) => char === '\n' ? count + 1 : count, 2);
            });

			process.stdin.once("readable", ()=> cancel());
            setTimeout(() => {
                if (!results) {
                    console.log("Timed out waiting for data");
                    cancel();
                }
            }, 5000);
        }
    )
    .help()
    .strict()
    .argv;
