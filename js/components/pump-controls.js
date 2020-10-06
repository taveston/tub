import { Box, Button, Grid, Typography, Divider, Paper, Switch } from "@material-ui/core";
import { PowerIcon } from "../components/icons.js";

export default function PumpControls({
	primaryActive = false,
	secondaryActive = false,
	onActivate = (primary, secondary) => { }
}) {
	const allActive = primaryActive || secondaryActive;

	return (
		<Paper>
			<Box p={1}>
				<Typography variant="subtitle1" display="block">Pumps</Typography>
			</Box>
			<Divider />
			<Box p={1}>
				<Grid container justify="center" alignItems="center">
					<Button
						color={allActive ? "primary" : "default"}
						size="large"
						startIcon={<PowerIcon />}
						onClick={() => onActivate(!allActive, !allActive)}
					>
						All
					</Button>
					<Button
						color={primaryActive ? "primary" : "default"}
						size="small"
						onClick={() => onActivate(!primaryActive, secondaryActive)}
					>
						Primary
					</Button>
					<Button
						color={secondaryActive ? "primary" : "default"}
						size="small"
						onClick={() => onActivate(primaryActive, !secondaryActive)}
					>
						Secondry
					</Button>
				</Grid>
			</Box>
		</Paper>
	);
}
