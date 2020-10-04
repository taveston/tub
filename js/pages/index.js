import Head from "next/head";
import { useState, useEffect } from "react";
import { CssBaseline, Container, ThemeProvider } from '@material-ui/core';
import { createMuiTheme } from '@material-ui/core/styles';

import { TemperatureDisplay } from "../components/temperature-display.js";
import { TubControls } from "../components/tub-controls.js";
import useSocket from "../hooks/useSocket.js";

export default function Home() {
    const [inputs, setInputs] = useState({ intakeTemperature: null });
    const [outputs, setOutputs] = useState({ targetTemperature: null });
	const [config, setConfig] = useState({ currentSetpoint: null });
	const [controls, setControls] = useState({ jets: "off", flow: "off" });

	const socket = useSocket("update", (type, object) => {
		switch (type) {
			case "input":
				setInputs(object);
				break;

			case "output":
				setOutputs(object);
				break;

			case "config":
				setConfig(object);
				break;

			case "controls":
				setControls(object);
				break;
		}
	});
    useEffect(() => socket.emit("query", ["input", "output", "config", "controls"]), []);

	const activatePumps = (mode) => {
		console.log("activate pumps (" + mode + ")");
		socket.emit("control", {
			jets: mode ? "on" : "off",
			flow: mode ? "on" : "off",
		});
	};

	const activateHeater = (activate) => {
		if (config) {
			console.log("activate heater (" + activate + ")");
			socket.emit("configure", {
				...config,
				currentSetpoint: activate ? 1 : 0
			});
		}
	};

    return (
		<ThemeProvider theme={createMuiTheme({ palette: { type: "dark" }})}>
			<Head>
				<title>Hot Tub Controls</title>
				<link rel="icon" href="/favicon.ico" />
				<link rel="stylesheet" href="https://fonts.googleapis.com/css?family=Roboto:300,400,500,700&display=swap" />
				<meta name="viewport" content="minimum-scale=1, initial-scale=1, width=device-width" />
			</Head>
			<CssBaseline />
			<Container maxWidth="sm">
				<TemperatureDisplay
					temp={inputs.intakeTemperature}
					setpoint={outputs.targetTemperature}
					heaterActive={inputs.heaterActive}
				/>
				<TubControls
					pumpsActive={controls.jets !== "off" || controls.flow !== "off"}
					readyMode={config.currentSetpoint != null && config.currentSetpoint !== 0}
					onActivatePumps={activatePumps}
					onActivateHeat={activateHeater}
				/>
			</Container>
		</ThemeProvider>
    );
};
