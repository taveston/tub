import { useState } from "react";
import { Fade, IconButton, Button, Box, Paper, Grid, Typography, Divider, Slider, Switch } from '@material-ui/core';
import { makeStyles } from '@material-ui/core/styles';
import { PowerIcon, FlameIcon } from "../components/icons.js";

const useStyles = makeStyles((theme) => ({
	setpoint: { cursor: "pointer" },
	toggleHeat: {
		height: "100%",
		width: "100%",
	}
}));

export default function TempDisplay({
	currentTemp = 0,
	setpoint = 0,
	heating = false,
	ready = false,
	onReady = () => {},
	onStandby = () => {},
	onAdjustTemp = (value) => {}
}) {
	const sliderMarks = [
		{ value: 8, label: "8°C" },
		{ value: 17, label: "17°C" },
		{ value: 26, label: "26°C" },
		{ value: 35, label: "35°C" },
		{ value: 42, label: "42°C" },
	];

	const classes = useStyles();

	const [ localSetpoint, setLocalSetpoint ] = useState(setpoint);

	const tempSlider = (
		<Fade in={ready}>
			<Box>
				<Divider />
				<Box py={1} px={3}>
					<Slider
						marks={sliderMarks}
						defaultValue={setpoint}
						step={0.1}
						min={8}
						max={42}
						onChange={(source, value) => setLocalSetpoint(value)}
						onChangeCommitted={(source, value) => {
							console.log("setpoint change");
							onAdjustTemp(value);
							setLocalSetpoint(null);
						}}
					/>
				</Box>
			</Box>
		</Fade>
	);

	const displaySetpoint = localSetpoint == null ? setpoint : localSetpoint;

	return (
		<Paper elevation={1}>
			<Box p={1} bgcolor="primary">
				<Typography variant="subtitle1" display="block">Temperature</Typography>
			</Box>
			<Divider />
			<Grid container justify="center">
				<Grid item xs={6}>
					<Box p={5} pl={8}>
						<Typography variant="h2" align="center">
							{currentTemp ? currentTemp.toFixed(1) : " - "}°
						</Typography>
					</Box>
				</Grid>
				<Grid item xs={1} container justify="flex-end">
					<Divider flexItem orientation="vertical" />
				</Grid>
				<Grid item xs={5}>
					<Button onClick={() => ready ? onStandby() : onReady()} className={classes.toggleHeat}>
						<Box pl={2}>
							<Typography variant="h5" align="center">
								{displaySetpoint ? displaySetpoint.toFixed(1) : " - "}°
							</Typography>
						</Box>
						{heating ? <FlameIcon fontSize="small" /> : null }
					</Button>
				</Grid>
			</Grid>
			{ready ? tempSlider : null}
		</Paper>
	);
}
