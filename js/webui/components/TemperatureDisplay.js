import { Box, Paper, Typography } from '@material-ui/core';
import { FlameIcon } from "./FlameIcon";

export const TemperatureDisplay = ({ temp, setpoint, heaterActive }) => (
	<Paper>
		<Box m="10">
			<Typography display="block" align="center" variant="h3" gutterBottom>
				{temp.toFixed(1)}&deg;C / {setpoint.toFixed(1)}&deg;C
			</Typography>
			{heaterActive ? <FlameIcon/> : null}
		</Box>
	</Paper>
);
