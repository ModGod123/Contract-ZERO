#!/bin/sh
# usage: run_tests.sh "<executable>" [suite]   exit status is non-zero if any check fails
exec $1 --bot "${2:-all}"
