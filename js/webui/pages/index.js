import Head from "next/head";
import styles from "../styles/Home.module.css";
import { useState, useEffect } from "react";

export default function Home() {
	const [ state, setState ] = useState({ 
		temp: 0.0,
		setpoint: 0.0
	});

	useEffect(() => {
		const timer = setInterval(async () => {
			const [ inputs, outputs ] = await Promise.all([
				fetch("/api/inputs").then(r => r.json()),
				fetch("/api/outputs").then(r => r.json())
			]);

			setState({
				temp: inputs.intakeTemperature,
				setpoint: outputs.targetTemperature
			});
		}, 1000);
		return () => clearInterval(timer);
	}, []);

	return (
		<div className={styles.container}>
			<Head>
				<title>Create Next App</title>
				<link rel="icon" href="/favicon.ico" />
			</Head>
			<main className={styles.main}>
				<h1>{state.temp.toFixed(1)} / {state.setpoint.toFixed(1)}</h1>
				<button>Start</button>
			</main>
		</div>
	);
}
