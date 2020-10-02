#!/usr/bin/env node
import yargs from "yargs";
import { ObjectTypeSet } from "./utils.js";
import watch from "./watch.js";

yargs(process.argv.slice(2))
    .command(
        "watch [objects..]",
        "Monitor service objects.",
        (yargs) => {
            yargs.positional("objects", {
                describe: "Objects to watch.",
                type: "string",
                choices: [...ObjectTypeSet.all(), "all"],
                default: "all"
            })
        },
        (argv) => {
            const results = null;
            let lines = 0;

	    const query = argv.objects.includes("all") ? ObjectTypeSet.all() : new ObjectTypeSet(argv.objects);

            const cancel = watch(query, (result) => {
                if (!results) {
                    results = {};
                }

                results[result.type] = result.data;

                if (lines) {
                    console.log(`\x1b[${lines}F)`);
                }

                const string = JSON.stringify(results, null, "\t");
                console.log(string);

                lines = [...string].reduce((count, char) => char === '\n' ? count + 1 : count, 0);
            });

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
