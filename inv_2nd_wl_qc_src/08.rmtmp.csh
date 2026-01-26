#!/bin/csh
set pdr = $1
set sid = $2

foreach xx (`ls $sid.*`)
if ($xx != $sid.txt) rm $xx
end
