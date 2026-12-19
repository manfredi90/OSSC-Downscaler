#!/bin/bash
# runall.sh <simbin> <cfgfile> [frames]: every configuration, in parallel
B=$1; C=$2; N=${3:-10}
export B N
xargs -d '\n' -P $(nproc) -I{} sh -c '$B "$1" $N' _ {} < $C | sort -n
