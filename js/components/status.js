import { Box, Grid, Card, CardHeader, CardContent, Typography } from "@material-ui/core";

import { LoopIcon, FlameIcon, WaveIcon } from "./icons.js";

import { makeStyles } from '@material-ui/core/styles';

const useStyles = makeStyles((theme) => ({
    active: {
		color: theme.palette.success.main,
        fontWeight: "bold"
    },
	notActive: {
        color: theme.palette.type === "light" ? theme.palette.grey[400] : theme.palette.grey[700]
	},
    root: { height: "100%" }
}));


function StatusIcon({ active, activeText, inactiveText, text, icon }) {
    const classes = useStyles();
    const className = active ? classes.active : classes.notActive;
    const Icon = icon;

    text =
        active && activeText ?  activeText :
        !active && inactiveText ? inactiveText : text;

    return (
        <Grid item xs={3} container alignItems="center">
            <Grid item><Icon className={className} fontSize="small" /></Grid>
            <Grid item><Typography className={className} variant="overline">{text}</Typography></Grid>
        </Grid>
    );
}

export default function StatusDisplay({
    heater = false,
    flowDetected = false,
    primaryPumpSlow = false,
    primaryPumpFast = false,
    secondaryPumpsActive = false
}){
    const classes = useStyles();
    const pumps = primaryPumpSlow || primaryPumpFast || secondaryPumpsActive;
    return (
        <Card className={classes.root}>
            <CardHeader title="Status" titleTypographyProps={{ color: "textSecondary"}} />
            <CardContent>
                <Grid container spacing={1} justify="space-around">
                    <StatusIcon text="Heater" icon={FlameIcon} active={heater} />
                    <StatusIcon text="Flow" icon={LoopIcon} active={flowDetected} />
                    <StatusIcon text="Pumps" icon={WaveIcon} active={pumps} />
                </Grid>
            </CardContent>
        </Card>
    );
}
