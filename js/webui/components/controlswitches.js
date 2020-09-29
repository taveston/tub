import { FormControlLabel, Switch } from '@material-ui/core';


export const ControlSwitches = ({ pumpsActive, readyMode, dispatch }) => {
	const activatePumps = async (mode) => {
		fetch("/api/controls", { 
			method: "POST",
			headers: {
				'Accept': 'application/json',
				'Content-Type': 'application/json'
			},
			body: JSON.stringify({
				flow: mode ? "rapid" : "off",
				jets: mode ? "rapid" : "off"
			})
		});
	};

	const activateHeater = async (activate) => {
		const config = await fetch("/api/config");
		config.currentSetpoint = activate ? 1 : 0;
		fetch("/api/config", { 
			method: "POST",
			headers: {
				'Accept': 'application/json',
				'Content-Type': 'application/json'
			},
			body: JSON.stringify(config)
		});
	};

	return (
		<>
			<FormControlLabel label="Pumps" control={
				<Switch color="primary" checked={pumpsActive} onChange={() => activatePumps(!pumpsActive)}  />
			} />
			<FormControlLabel label="Heat" control={
				<Switch color="secondary" checked={readyMode} onChange={() => activateHeater(!readyMode)} />
			} />
		</>
	);
);
