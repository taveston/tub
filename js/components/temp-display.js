import { Card, CardHeader, CardContent, Typography } from '@material-ui/core';
import { makeStyles } from '@material-ui/core/styles';

const useStyles = makeStyles((theme) => ({ root: { height: "100%" } }));

export default function TempDisplay({ currentTemp = 0 }) {
    const classes = useStyles();
    return (
        <Card className={classes.root}>
            <CardHeader title="Water temperature" titleTypographyProps={{ color: "textSecondary" }} />
            <CardContent>
                <Typography variant="h5">
                    {currentTemp == null
                        ?  <Typography color="textSecondary">Loading...</Typography>
                        : `${currentTemp.toFixed(1)}°`
                    }
                </Typography>
            </CardContent>
        </Card>
    );
}

