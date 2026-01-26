#!/bin/csh
##  writed by Lin,S.F. in 2021 for CWB tide QC & fill MIN0
##  argument
if ($#argv == 1) goto goodargs
echo " "
echo "Usage: $0 arg1 arg2 arg3 arg4 ...      "
echo "       arg1 = station ID               "
echo " "
exit
 
goodargs:
##  e.g. sid = 1146
set sid = $1

##  program directory
set pdr = /home/linsf/Tide/Programs

##  symbolic link harmonic constant directory, st_info
#if !(-e HC) ln -s $pdr/HC2 HC
#if !(-e SL_st.pos2020s_49) ln -s $pdr/SL_st.pos2020s_49

##  process
$pdr/eint/01.6min.csh $pdr $sid
$pdr/eint/02.terr.csh $pdr $sid
$pdr/eint/03.fgap.csh $pdr $sid
$pdr/eint/04.slope.csh $pdr $sid
$pdr/eint/05.fBslp.csh $pdr $sid
$pdr/eint/06.pre.csh $pdr $sid
$pdr/eint/07.fMIN0.csh $pdr $sid
$pdr/eint/08.rmtmp.csh $pdr $sid
