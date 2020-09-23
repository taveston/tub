import { Box, Paper, Typography } from '@material-ui/core';
import { FlameIcon } from "./FlameIcon";

export const TemperatureDisplay = ({ temp, setpoint }) => (
	<Paper>
		<Box m="10">
			<Typography display="block" align="center" variant="h3" gutterBottom>
				{temp.toFixed(1)} / {setpoint.toFixed(1)}
			</Typography>
			{state.heaterActive ? <FlameIcon/> : null}
		</Box>
	</Paper>
);
