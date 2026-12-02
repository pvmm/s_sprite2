#!/bin/bash
# Build s_sprite2 test ROM
clear

if type -P node; then
	node ../../../engine/script/js/build.js $1 $2 $3 $4 $5 $6 $7 $8 $9
else
	../../../tools/build/Node/node ../../../engine/script/js/build.js $1 $2 $3 $4 $5 $6 $7 $8 $9
fi
