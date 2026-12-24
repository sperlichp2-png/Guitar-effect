#!/bin/sh
# Skripty stránky sdílejí jména. Složí je za sebe v pořadí z index.html a najde dvojí deklaraci.
cd "$(dirname "$0")/../app/src/main/assets" && cat $(grep -o '<script src="[^"]*' index.html | cut -d'"' -f2) > /tmp/vse.js && node --check /tmp/vse.js && echo "jmena v poradku"
