#!/bin/csh
set pdr = $1
set sid = $2

set nB = 12    # skip for bad data number exceed
set nC = 3.0  # threshold nC*slpC
set tf = 0.0  # extra factor for Typhoon duration

set sfn = $pdr/SL_st.pos
set ns = `awk 'END {print NR}' $sfn`
set j = 1
while ($j <= $ns)
set sjd = `awk "NR == $j {print "\$1"}" $sfn`
set slpC = `awk "NR == $j {print "\$7"}" $sfn`
if ($sjd == $sid) goto BAD
@ j ++
end
echo "Cannot find "$sid" in "$sfn"."
echo "Program must be interrupted."
exit

BAD:
set ifn = $sid.slp
set ofn = eint_$sid.txt
#if (-e $ofn) rm $ofn
$pdr/sl_fBslp $sid $nB $slpC $nC $tf $ifn tmp1
$pdr/combBadF tmp1 $ofn
rm tmp1
