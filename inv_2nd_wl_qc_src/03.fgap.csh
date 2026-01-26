#!/bin/csh
set pdr = $1
set sid = $2

set ifn = $sid.6min
set ofn = $sid.fgap
set cT0 = `head -1 $ifn | awk '{print substr($s,1,12)}'`
set cT1 = `tail -1 $ifn | awk '{print substr($s,1,12)}'`
$pdr/sl_fillgap $ifn $ofn $cT0 $cT1 6
