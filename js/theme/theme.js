import { createMuiTheme } from '@material-ui/core/styles';

export default function createTheme(prefersDarkMode) {
	return createMuiTheme({
		palette: { type: prefersDarkMode ? "dark" : "light" }
	});
}
