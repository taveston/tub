import { useState, useEffect } from "react";
import { AppBar, Box, Button, Container, CssBaseline, IconButton, Grid, Toolbar, Typography, ThemeProvider } from '@material-ui/core';
import { Alert, AlertTitle } from '@material-ui/lab';

import useSocket from "../hooks/useSocket.js";

import { MenuIcon } from "../components/icons.js";
import PumpControls from "../components/pump-controls.js";
import TempDisplay from "../components/temp-display.js";
import Thermostat from "../components/thermostat.js";
import StatusDisplay from "../components/status.js";

export default function Home() {
	const [inputs, setInputs] = useState({ intakeTemperature: null, heaterActive: false, flags: [] });
    const [outputs, setOutputs] = useState({ targetTemperature: null });
	const [config, setConfig] = useState({ currentSetpoint: null });
	const [controls, setControls] = useState({ jets: "off", flow: "off" });
	const [hasError, setError] = useState(false);

	const socket = useSocket("update", (type, object) => {
		switch (type) {
			case "input":
				setInputs({ ...object, loaded: true });
				break;

			case "output":
				setOutputs({ ...object, loaded: true });
				break;

			case "config":
				setConfig({ ...object, loaded: true });
				break;

			case "controls":
				setControls({ ...object, loaded: true });
				break;
		}
	});
	useSocket("service-error", () => setError(true));
	useEffect(() => { socket.emit("query", ["input", "output", "config", "controls"]); }, []);

	const activatePumps = (primary, secondary) => {
		socket.emit("control", {
			flow: primary,
			jets: secondary,
		});
	};

	const setReady = (ready) => {
		if (config.loaded) {
			socket.emit("configure", {
				...config,
				currentSetpoint: ready ? 1 : 0
			});
		}
	};

	const changeSetpoint = (value) => {
		if (config.loaded) {
			socket.emit("configure", {
				...config,
				setpoints: [ 8, value ]
			});
		}
	};

	const errorAlert = hasError ? (
        <Alert severity="error" action={
            <Button color="inherit" size="small" onClick={() => window.location.reload(false)}>Reload</Button>
        }>
            <AlertTitle>Connection problem</AlertTitle>
            There was a problem connecting to the controller service.
        </Alert>
	) : null;

    return (
		<>
			<AppBar position="sticky">
				<Toolbar>
                    <IconButton edge="start" color="inherit" aria-label="menu">
                      <MenuIcon />
                    </IconButton>
					<Typography variant="h6">
						Hot tub
					</Typography>
				</Toolbar>
			</AppBar>
			<Container>
                <Box my={1}>
                    <Grid container spacing={1} alignItems="stretch">
                        <Grid item xs={12}>
                            {errorAlert}
                        </Grid>
                        <Grid item xs={12} md={4}>
                            <StatusDisplay
                                heater={inputs.flags.includes("heater_active")}
                                flowDetected={inputs.flags.includes("flow_detected")}
                                primaryPumpSlow={inputs.flags.includes("flow_active_normal")}
                                primaryPumpFast={inputs.flags.includes("flow_active_rapid")}
                                secondaryPumpsActive={inputs.flags.includes("jets_active")}
                            />
                        </Grid>
                        <Grid item xs={12} sm={6} md={4}>
                            <TempDisplay currentTemp={inputs.intakeTemperature} />
                        </Grid>
                        <Grid item xs={12} sm={6} md={4}>
                            <Thermostat
                                setpoint={outputs.targetTemperature}
                                ready={config.currentSetpoint == 1}
                                onAdjustTemp={changeSetpoint}
                                onChangeMode={setReady}
                            />
                        </Grid>
                        <Grid item xs={12} md={12}>
                            <PumpControls
                                primaryMode={controls.flow}
                                secondaryMode={controls.jets}
                                onActivate={activatePumps}
                            />
                        </Grid>
                    </Grid>
                </Box>
			</Container>
		</>
    );
};
