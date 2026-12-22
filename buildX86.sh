#!/bin/sh
set -eu

make clean
make
cd output/x86/bin
exec ./app