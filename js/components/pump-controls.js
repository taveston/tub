import { Box, Button, Grid, Typography, Divider, Paper, Switch } from "@material-ui/core";
import { PowerIcon } from "../components/icons.js";

export default function PumpControls({
	primaryActive = false,
	secondaryActive = false,
	onActivate = (primary, secondary) => { }
}) {
	return (
		<Paper>
			<Box p={1}>
				<Typography variant="subtitle1" display="block">Pumps</Typography>
			</Box>
			<Divider />
			<Box p={1}>
				<Grid container justify="center" alignItems="center">
					<Button
						color={primaryActive && secondaryActive ? "primary" : "default"}
						size="large"
						startIcon={<PowerIcon />}
						onClick={() => onActivate(true, true)}
					>
						All
					</Button>
					<Button
						color={primaryActive ? "primary" : "default"}
						size="small"
						onClick={() => onActivate(true, false)}
					>
						Primary
					</Button>
					<Button
						color={secondaryActive ? "primary" : "default"}
						size="small"
						onClick={() => onActivate(false, true)}
					>
						Secondry
					</Button>
				</Grid>
			</Box>
		</Paper>
	);
}
