#!/bin/csh

foreach i ( $* )
	set	base = `basename $i .zon`

	echo	$base

	rm -f $base.are

	if ( -r $base.wld && ! -z $base.wld ) then
		echo '#ROOMS' >> $base.are
		fgrep -v '$~' $base.wld >> $base.are
	endif

	if ( -r $base.mob && ! -z $base.mob ) then
		echo '#MOBILES' >> $base.are
		fgrep -v '$~' $base.mob >> $base.are
	endif

	if ( -r $base.obj && ! -z $base.obj ) then
		echo '#OBJECTS' >> $base.are
		fgrep -v '$~' $base.obj >> $base.are
	endif

	if ( -r $base.zon && ! -z $base.zon ) then
		echo '#ZONE' >> $base.are
		fgrep -v '$~' $base.zon >> $base.are
	endif

	if ( -r $base.shp && ! -z $base.shp ) then
		echo '#SHOPS' >> $base.are
		fgrep -v '$~' $base.shp >> $base.are
	endif

	if ( -r $base.ext && ! -z $base.ext ) then
		fgrep -v '$~' $base.ext >> $base.are
	endif

end

