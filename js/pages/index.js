import Head from "next/head";
import io from "socket.io-client";
import { useState, useEffect } from "react";
import { CssBaseline, Container, ThemeProvider } from '@material-ui/core';
import { createMuiTheme } from '@material-ui/core/styles';

import { TemperatureDisplay } from "../components/temperature-display.js";

export default function Home() {
    const [inputs, setInputs] = useState({ intakeTemperature: null });
    const [outputs, setOutputs] = useState({ targetTemperature: null });

    useEffect(() => {
        const socket = io();
        socket.emit("query", ["inputs", "outputs"]);
        socket.on("update", (type, object) => {
            switch (type) {
                case "inputs":
                    setInputs(object);
                    break;

                case "outputs":
                    setOutputs(object);
                    break;
            }
        });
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
				<TemperatureDisplay
					temp={state.inputs.intakeTemperature}
					setpoint={state.outputs.targetTemperature}
					heaterActive={state.inputs.heaterActive}
					dispatch={dispatch}
				/>
			</Container>
		</ThemeProvider>
    );
};
