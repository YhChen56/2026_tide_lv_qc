#!/bin/csh
set pdr = $1
set sid = $2

$pdr/fillMIN0 $sid
set ifn = $sid.fMIN0
set ofn = eint_$sid.txt
cat $ifn >> $ofn
