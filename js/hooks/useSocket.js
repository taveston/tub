import { useEffect } from 'react';
import io from 'socket.io-client';

const socket = io();

export default function useSocket(eventName, handler) {
	if (eventName) {
		useEffect(
			() => {
				socket.on(eventName, handler);
				return () => socket.off(eventName, handler);
			},
			[eventName, handler]
		);
	}
	return socket;
};
