#!/bin/csh
set pdr = $1
set sid = $2

##
set ifn = $sid.fgap
set cT0 = `head -1 $ifn | awk '{print $1}'`
set cT1 = `tail -1 $ifn | awk '{print $1}'`
#echo $cT0 $cT1
#tln $ifn

##  HC to Pre
set sfn = $pdr/SL_st.pos
set ns = `awk 'END {print NR}' $sfn`
set j = 1
while ($j <= $ns)
set sjd = `awk "NR == $j {print "\$1"}" $sfn`
set lon = `awk "NR == $j {print "\$2"}" $sfn`
set lat = `awk "NR == $j {print "\$3"}" $sfn`
if ($sjd == $sid) goto PRE
@ j ++
end
echo "stID does not exist in "$sfn
goto END

PRE:
set pfn = $sid.pre
echo $lon $lat >! inp
echo $pdr/HC/$sid.hc   >> inp
echo $pdr/HC/$sid.hc   
echo $cT0      >> inp
echo "6"       >> inp
echo $cT1      >> inp
echo $pfn      >> inp
$pdr/hc2tide < inp
#rm inp

END:
