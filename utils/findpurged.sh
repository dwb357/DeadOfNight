#!/bin/csh -f

cd $DIKULIB

foreach file ( purged/purged-*.gz )
	echo $file
	gzip -dc $file | tar tvf - | fgrep -i $1
end
