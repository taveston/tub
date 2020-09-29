import Head from "next/head";
import { CssBaseline, Container, ThemeProvider } from '@material-ui/core';
import { createMuiTheme } from '@material-ui/core/styles';
import { useState, useEffect } from "react";

import { HEATER_ACTIVE } from "../api/tub/constants";
import { TemperatureDisplay } from "../components/TemperatureDisplay";
import { ControlSwitches } from "../components/controlswitches";

export default function Home() {
	const [ state, dispatch ] = useReducer(
		(state, action) => {
			switch (action.type) {
				case "set-controls":
					return { ...state, controls: action.payload };

				case "set-config":
					return { ...state, config: action.payload };

				case "set-inputs":
					return { ...state, inputs: action.payload };

				case "set-outputs":
					return { ...state, outputs: action.payload };
			}
		},
		{
			controls: null, 
			inputs: null,
			outputs: null,
			config: null
		});

	useEffect(() => {
		const timer = setInterval(async () => {
			fetch("/api/inputs").then(r => dispatch({ type: "set-inputs", payload: r.json()),
			fetch("/api/outputs").then(r => dispatch({ type: "set-outputs", payload: r.json()),
			fetch("/api/config").then(r => dispatch({ type: "set-config", payload: r.json()),
			fetch("/api/controls").then(r => dispatch({ type: "set-controls", payload: r.json()),
		}, 5000);
		return () => clearInterval(timer);
	});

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
					temp={state.inputs.intakeTemperature}
					setpoint={state.outputs.targetTemperature}
					heaterActive={state.inputs.heaterActive}
					dispatch={dispatch}
				/>
				<ControlSwitches deviceState={state} dispatch={dispatch} />
			</Container>
		</ThemeProvider>
	);
}
