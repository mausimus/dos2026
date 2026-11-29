#!/bin/bash

# make sure to have these set to your Open Watcom env
#export WATCOM=/usr/bin/watcom
#export PATH=$WATCOM/binl64:$WATCOM/binl:$PATH
#export EDPATH=$WATCOM/eddat
#export INCLUDE=$WATCOM/lh

ide2make -p whisker.wpj
wmake -f whisker.mk -a -e -h
mv BIN/WHISKER.exe WHISKER.EXE
