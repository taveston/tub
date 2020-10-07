import { Divider, Box, Button, Grid, Card, CardActions, CardHeader, CardContent, Collapse, Input, Slider, Typography } from "@material-ui/core";
import { makeStyles } from '@material-ui/core/styles';
import { useState } from "react";

const useStyles = makeStyles((theme) => ({
    cardContent: {
        padding: 0
    },
    root: { height: "100%" }
}));

function LoadingIndicator() {
    return <Box mx={2}><Typography color="textSecondary">Loading...</Typography></Box>;
}

export default function Thermostat({
    setpoint = null,
    ready = false,
    onAdjustTemp = (value) => { },
    onChangeMode = (ready) => { }
}) {
    const [displayValue, setValue] = useState(setpoint);
    const classes = useStyles();

	const sliderMarks = [
		{ value: 8, label: "8°C" },
		{ value: 42, label: "42°C" },
	];

    const updateValue = (value) => setValue(value);
    const commitValue = (value) => {
        updateValue(null);
        onAdjustTemp(value);
    };

    const content = setpoint == null ? <LoadingIndicator /> : (
        <Collapse in={ready}>
            <Box mx={4}>
                <Grid container spacing={3}>
                    <Grid item xs>
                        <Slider
                            value={displayValue != null ? displayValue : setpoint}
                            step={0.1}
                            marks={sliderMarks}
                            step={0.1}
                            min={8}
                            max={42}
                            onChange={(_, value) => updateValue(value)}
                            onChangeCommitted={(_, value) => commitValue(value)}
                        />
                    </Grid>
                    <Grid item>
                        <Input
                            value={displayValue != null ? displayValue : setpoint}
                            onChange={(ev) => commitValue(Number(ev.target.value))}
                            margin="dense"
                            inputProps={{ step: 0.1, min: 8, max: 42, type: "number" }}
                        />
                    </Grid>
                </Grid>
            </Box>
        </Collapse>
    );

    return (
        <Card className={classes.root}>
            <CardHeader title="Heater setting" titleTypographyProps={{ color: "textSecondary" }} />
            <CardContent className={classes.cardContent}>{content}</CardContent>
            <CardActions>
                <Button color="primary" onClick={() => onChangeMode(!ready)}>{ready ? "Turn off" : "Turn on"}</Button>
            </CardActions>
        </Card>
    );
}
