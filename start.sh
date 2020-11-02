#!/bin/bash
sudo pm2 start "tubd -F" --name tubd
cd js/
npm start
