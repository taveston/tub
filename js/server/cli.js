#!/usr/bin/env node

const yargs = require("yargs");
const { ObjectTypeSet } = require("./utils");
const { TubClient } = require("../server/service-client");

const time24Pattern = /^(0?[0-9]|1[0-9]|2[0-3]):([0-5][0-9])$/;

function outputResults(results, backtrack = 0) {
	const string = JSON.stringify(results, null, "\t");
	if (backtrack) {
		console.log(`\x1b[${backtrack}F\x1b[0J${string}`);
	} else {
		console.log(string);
	}

	return [...string].reduce((count, char) => char === '\n' ? count + 1 : count, 1);
}

async function writeValues(argv, client) {
	// shorthand options
	if (argv.ready) {
		argv.configActiveSetpoint = 1;
	}

	if (argv.standby) {
		argv.configActiveSetpoint = 0;
	}

	if (argv.on) {
		argv.jets = "on";
		argv.flow = "on";
		argv.configSetpoint = 1;
	}

	if (argv.off) {
		argv.jets = "off";
		argv.flow = "off";
		argv.configSetpoint = 0;
	}

	if (argv.jets || argv.flow) {
		await client.query(["controls"]);
		const response = await client.recieve("controls");
		const controls = response.data;

		if (argv.jets) {
			controls.jets = argv.jets;
		}

		if (argv.flow) {
			controls.flow = argv.flow;
		}

		await client.control(controls);
	}

	if (argv.configTimeout != null || argv.configSetpoints != null || argv.configActiveSetpoint != null || argv.schedule != null) {
		await client.query(["config"]);
		const response = await client.recieve("config");
		const config = response.data;

		if (argv.configTimeout != null) {
			config.timeout = argv.configTimeout;
		}

		if (argv.configSetpoints != null) {
			config.setpoints = argv.configSetpoints;
		}

		if (argv.configActiveSetpoint != null) {
			config.currentSetpoint = argv.configActiveSetpoint;
		}

		if (argv.schedule) {
			config.filtrationSchedule = [];
			while (argv.schedule.length > 0) {
				const [ time, duration ] = argv.schedule;
				const [ , hour, minute ] = time.match(time24Pattern);

				config.filtrationSchedule.push({ 
					startTime: (hour * 60 * 60) + (minute * 60),
					duration: duration * 60
				});

				argv.schedule.splice(0, 2);
			}
		}

		await client.configure(config);
	}
}

async function queryValues(argv, client) {
	if (argv.fetch && argv.fetch.every(o => o === "none")) {
		return;
	}

	let abort = false;
	const keyboardInput =
		new Promise(resolve => process.stdin.once("readable", resolve)).then(() => abort = true);

	const query = argv.fetch.includes("all") ? ObjectTypeSet.all() : new ObjectTypeSet(argv.fetch);
	await client.query(query, argv.watch);

	const results = {};
	const recieved = new ObjectTypeSet();
	let backtrack = 0;

	do {
		const result = await Promise.race([ client.recieve(), keyboardInput ]);
		if (!abort) {
			const { type, data } = result;
			results[type] = data;
			recieved.add(type);
			backtrack = outputResults(results, backtrack);
		}
	}
	while (!abort && (argv.watch || !recieved.equalTo(query)));
}

async function main(argv) {
	const client = new TubClient();

	if (argv.kill) {
		await client.shutdown();
	} else {
		await writeValues(argv, client);
		await queryValues(argv, client);
	}

	// force pending promises to resolve
	process.stdin.destroy();
	client.close();
}

main(yargs(process.argv.slice(2))
	.option("kill", {
		describe: "Send a terminate command to the control service",
		type: "boolean",
	})
	.option("fetch", {
		describe: "Filter returned objects.",
		type: "array",
		choices: [...ObjectTypeSet.all(), "all", "none"],
		default: ["all"]
	})
	.option("watch", {
		alias: "w",
		describe: "Continue to monitor for changes until enter is pressed.",
		type: "boolean",
	})
	.option("on", {
		describe: "Turns all the pumps on, selects setpoint 1.",
		type: "boolean",
	})
	.option("off", {
		describe: "Turns all the pumps off, selects setpoint 0.",
		type: "boolean",
	})
	.option("jets", {
		describe: "Activate the jet pumps",
		alias: "j",
		choices: ["off", "on"]
	})
	.option("flow", {
		describe: "Activate the flow pumps",
		alias: "f",
		choices: ["off", "on", "slow"]
	})
	.option("config-timeout", {
		describe: "The amount of time in seconds pumps can run for before they are shut off automatically",
		alias: "t",
		type: "number",
	})
	.option("config-setpoints", {
		description: "Replaces the stored setpoints",
		type: "array",
	})
	.option("config-active-setpoint", {
		description: "Sets the active setpoint index",
		type: "number",
	})
	.option("ready", {
		describe: "Equivalent to --config-active-setpoint=1",
		type: "boolean",
	})
	.option("standby", {
		describe: "Equivalent to --config-active-setpoint=0",
		type: "boolean",
	})
	.option("schedule", {
		describe: "Replaces the filtration schedule",
		nargs: 2
	})
	.group(["jets", "flow"], "Controls:")
	.group(["config-timeout", "config-setpoints", "config-active-setpoint", "schedule"], "Configuration:")
	.group(["ready", "standby", "on", "off"], "Shorthand:")
	.group(["watch", "fetch"], "Query:")
	.check((argv) => {
		if (argv.schedule) {
			for (let i = 0; i < argv.schedule.length; i += 2) {
				if (!time24Pattern.test(argv.schedule[i])) {
					throw Error(`HH:MM expected`);
				}
			}
		}
		return true;
	})
    .help()
    .strict()
    .argv);
