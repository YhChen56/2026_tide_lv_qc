#!/bin/csh
set pdr = $1
set sid = $2

set ifn = $sid.fgap
set ofn = $sid.slp
$pdr/sl_slope $ifn $ofn
