import { Card, CardHeader, CardContent, FormGroup, FormControlLabel, Switch } from "@material-ui/core";
import { makeStyles } from '@material-ui/core/styles';

const useStyles = makeStyles((theme) => ({
	indent: {
		paddingLeft: theme.spacing(1),
	},
    root: { height: "100%" }
}));

export default function PumpControls({
	primaryMode = "off",
	secondaryMode = "off",
	onActivate = (primary, secondary) => { }
}) {
    const classes = useStyles();

	const allOn = primaryMode === "on" && secondaryMode === "on";
	const mainOn = primaryMode === "on";
    const othersOn = secondaryMode === "on";
	const flowOn = primaryMode === "on" || primaryMode === "slow";

    const toggleAll = () => onActivate(allOn ? "off" : "on", allOn ? "off" : "on");
    const toggleMain = () => onActivate(mainOn ? "off" : "on", secondaryMode);
    const toggleOthers = () => onActivate(primaryMode, othersOn ? "off" : "on");
    const toggleFlow = () => onActivate(flowOn ? "off" : "slow", secondaryMode);

	return (
        <Card className={classes.root}>
            <CardHeader title="Pump controls" titleTypographyProps={{ color: "textSecondary" }} />
            <CardContent>
                <FormGroup>
                    <FormControlLabel control={<Switch checked={allOn} onClick={toggleAll} />} label="All" />
                    <FormControlLabel control={<Switch checked={mainOn} onClick={toggleMain} />} label="Main" className={classes.indent} />
                    <FormControlLabel control={<Switch checked={othersOn} onClick={toggleOthers} />} label="Others" className={classes.indent} />
                    <FormControlLabel control={<Switch checked={flowOn} onClick={toggleFlow} />} label="Circulation" className={classes.indent} />
                </FormGroup>
            </CardContent>
		</Card>
	);
}
