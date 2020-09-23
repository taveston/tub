import Head from "next/head";
import { CssBaseline, Container, ThemeProvider } from '@material-ui/core';
import { createMuiTheme } from '@material-ui/core/styles';
import { useState, useEffect } from "react";

import { HEATER_ACTIVE } from "../api/tub/constants";
import { TemperatureDisplay } from "../components/TemperatureDisplay";
import { ControlSwitches } from "../components/controlswitches";

export default function Home() {
	const [ state, setState ] = useState({ 
		temp: 0.0,
		setpoint: 0.0,
		ready: false,
		pumps: false,
		heaterActive: false
	});

	useEffect(() => {
		const timer = setInterval(async () => {
			const [ inputs, outputs, config, controls ] = await Promise.all([
				fetch("/api/inputs").then(r => r.json()),
				fetch("/api/outputs").then(r => r.json()),
				fetch("/api/config").then(r => r.json()),
				fetch("/api/controls").then(r => r.json())
			]);

			setState({
				temp: inputs.intakeTemperature,
				setpoint: outputs.targetTemperature,
				ready: config.currentSetpoint !== 0,
				pumps: controls.jets != "off" && controls.flow != "off",
				heaterActive: (inputs.flags & HEATER_ACTIVE) != 0
			});
		}, 5000);
		return () => clearInterval(timer);
	}, []);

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
				<TemperatureDisplay temp={state.temp} setpoint={state.setpoint} />
				<ControlSwitches readyMode={state.heaterActive} pumpsActive={state.pumps} />
			</Container>
		</ThemeProvider>
	);
}
