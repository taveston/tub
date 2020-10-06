import React from "react";
import Head from "next/head";
import { CssBaseline, ThemeProvider } from "@material-ui/core";
import useMediaQuery from "@material-ui/core/useMediaQuery";
import createTheme from "../theme/theme.js";

export default function App({ Component, pageProps }) {
	const prefersDarkMode = useMediaQuery("(prefers-color-scheme: dark)");
	const theme = React.useMemo(() => createTheme(prefersDarkMode), [prefersDarkMode])

	return (
		<>
			<Head>
				<title>Hot Tub</title>
				<meta name="viewport" content="minimum-scale=1, initial-scale=1, width=device-width" />
				<meta name="theme-color" content={theme.palette.primary.main} />
				<link rel="icon" type="image/svg" href="/favicon.svg" />
			</Head>
			<ThemeProvider theme={theme}>
				<CssBaseline />
				<Component {...pageProps} />
			</ThemeProvider>
		</>
	);
}
