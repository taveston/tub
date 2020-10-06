import { useState, useEffect } from "react";
import { AppBar, Box, Button, CssBaseline, Container, Toolbar, Typography, ThemeProvider } from '@material-ui/core';
import { Alert, AlertTitle } from '@material-ui/lab';

import useSocket from "../hooks/useSocket.js";

import PumpControls from "../components/pump-controls.js";
import TempDisplay from "../components/temp-display.js";

export default function Home() {
	const [inputs, setInputs] = useState({ intakeTemperature: null, heaterActive: false, flags: [] });
    const [outputs, setOutputs] = useState({ targetTemperature: null });
	const [config, setConfig] = useState({ currentSetpoint: null });
	const [controls, setControls] = useState({ jets: "off", flow: "off" });
	const [hasError, setError] = useState(false);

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
	useSocket("service-error", () => setError(true));
	useEffect(() => { socket.emit("query", ["input", "output", "config", "controls"]); }, []);

	const activatePumps = (primary, secondary) => {
		socket.emit("control", {
			flow: primary ? "on" : "off",
			jets: secondary ? "on" : "off",
		});
	};

	const setReady = (ready) => {
		if (config) {
			socket.emit("configure", {
				...config,
				currentSetpoint: ready ? 1 : 0
			});
		}
	};

	const changeSetpoint = (value) => {
		socket.emit("configure", {
			...config,
			setpoints: [ 0, value ]
		});
	};

	const errorAlert = hasError ? (
		<Box my={3}>
			<Alert severity="error" action={
				<Button color="inherit" size="small" onClick={() => window.location.reload(false)}>Reload</Button>
			}>
				<AlertTitle>Connection problem</AlertTitle>
				There was a problem connecting to the controller service.
			</Alert>
		</Box>
	) : null;

    return (
		<>
			<AppBar position="sticky">
				<Toolbar>
					<Typography variant="h4">
						Hot tub
					</Typography>
				</Toolbar>
			</AppBar>
			<Container maxWidth="xs">
				{errorAlert}
				<Box my={3}>
					<TempDisplay
						currentTemp={inputs.intakeTemperature}
						setpoint={outputs.targetTemperature}
						heating={inputs.flags.includes("heater_active")}
						ready={config.currentSetpoint == 0}
						onReady={() => setReady(true)}
						onStandby={() => setReady(false)}
						onAdjustTemp={changeSetpoint}
					/>
				</Box>
				<Box my={3}>
					<PumpControls
						primaryActive={inputs.flags.some(x => x == "flow_active_normal" || x == "flow_active_rapid" )}
						secondaryActive={inputs.flags.includes("jets_active")}
						onActivate={activatePumps}
					/>
				</Box>
			</Container>
		</>
    );
};
