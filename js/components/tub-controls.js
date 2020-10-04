
import { FormControlLabel, Switch } from '@material-ui/core';

export const TubControls = ({ pumpsActive, readyMode, onActivatePumps, onActivateHeat }) => (
	<>
		<FormControlLabel label="Pumps" control={
			<Switch color="primary" checked={pumpsActive} onChange={() => onActivatePumps(!pumpsActive)}  />
		} />
		<FormControlLabel label="Heat" control={
			<Switch color="secondary" checked={readyMode} onChange={() => onActivateHeat(!readyMode)} />
		} />
	</>
);
