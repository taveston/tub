import { Box, Button, Grid, Typography, Divider, Paper, Switch } from "@material-ui/core";
import { PowerIcon } from "../components/icons.js";

export default function PumpControls({
	primaryMode = "off",
	secondaryMode = "off",
	onActivate = (primary, secondary) => { }
}) {
	const primaryActive = primaryMode == "on";
	const secondaryActive = secondaryMode == "on";
	const circulationActive = primaryMode == "slow";
	const allActive = primaryActive && secondaryActive;

	return (
		<Paper>
			<Box p={1}>
				<Typography variant="subtitle1" display="block">Pumps</Typography>
			</Box>
			<Divider />
			<Box p={1}>
				<Grid container justify="center" alignItems="center">
					<Button
						color={allActive ? "secondary" : "default"}
						size="large"
						startIcon={<PowerIcon />}
						onClick={() => onActivate(allActive ? "off" : "on", allActive ? "off" : "on")}
					>
						All
					</Button>
					<Button
						color={primaryActive ? "secondary" : "default"}
						size="small"
						onClick={() => onActivate(primaryActive ? "off" : "on", secondaryMode)}
					>
						Primary
					</Button>
					<Button
						color={secondaryActive ? "secondary" : "default"}
						size="small"
						onClick={() => onActivate(primaryMode, secondaryActive ? "off" : "on")}
					>
						Secondry
					</Button>
					<Button
						color={circulationActive ? "secondary" : "default"}
						size="small"
						onClick={() => onActivate(primaryMode == "slow" ? "off" : "slow", secondaryMode)}
					>
						Circulation
					</Button>
				</Grid>
			</Box>
		</Paper>
	);
}
