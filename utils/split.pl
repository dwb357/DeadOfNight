#!/usr/bin/perl

local	@object, @oused;
local	@mobiles, @mused;
local	@rooms;
local	$start = 0;

sub load_diku {
    local   ($file, *items) = @_;

    open(FILE, $file) or die "Can't open " . $file . ": $!\n";

    print STDERR "Loading " . $file;

    while(<FILE>) {
	if(/^\#(\d+)$/) {		# start of new item
	    if(defined($vnum)) {	# save any item we're building
		$items{$vnum} = $data;
	    }
	    $data = "";
	    $vnum = $1;
	} elsif(/^\$\~$/) {
	    if(defined($vnum)) {	# save any item we're building
		$items{$vnum} = $data;
	    }
	    undef $vnum;
	} else {
	    $data .= $_;
	}
    }

    if(defined($vnum)) {		# save any item we're building
	$items{$vnum} = $data;
    }

    close(FILE);

    print STDERR "\n";
}

sub derive_name {
    local	($name) = @_;

    $file = $name;
    $file =~ s/\'//g;		# delete 's
    $file =~ s/[ \/]/_/g;	# replace illegal chars with _
    $file =~ s/\&/and/g;	# turn & into and to avoid shell confusion
    
    return $file;
}

sub start_zone {
    local	($number, $name, $start, $end, $period, $flags) = @_;

    $basename = &derive_name($name);

    printf("%-30.30s %5d %5d %3d %1d\n",
	   $basename, $start, $end, $period, $flags);

    # just go ahead and process the .wld file while we're here
    $file = $basename . ".wld";
    open(WLD, ">" . $file) or die $file . ": $!\n";

    for($room = $start ; $room <= $end ; $room++) {
	if(defined($rooms{$room})) {
	    printf WLD "#%d\n", $room;
	    print WLD $rooms{$room};
	}
    }

    close WLD;

    $file = $basename . ".zon";
    open(ZON, ">" . $file) or die $file . ": $!\n";

    printf ZON "#%d\n", $number;
    print  ZON $name . "~\n";
    printf ZON "%d %d %d\n", $end, $period, $flags;

    undef %ozone;
    undef %mzone;
}

sub room_check {
    local	($room, $start, $end, $line) = @_;

    if($room < $start || $room > $end) {
	printf STDERR "Room out of zone: %d, %d-%d\n", $room, $start, $end;
	printf STDERR "\tat: " . $line;
    }
    if(!defined($rooms{$room})) {
	printf STDERR "Non-existant room in zone: $d\n", $room;
	printf STDERR "\tat: " . $line;
    }
}

sub use_mob {
    local	($zone, $vnum, $line) = @_;

    if(!defined($mobiles{$vnum})) {
	printf STDERR "Non-existant mob in zone: $d\n", $vnum;
	printf STDERR "\tat: " . $line;
    } elsif(!defined($mused{$vnum}) || $mused{$vnum} != $zone) {
	$mused{$vnum} = 1;
	$mzone{$vnum} = 1;
    }
}

sub use_obj {
    local	($zone, $vnum, $line) = @_;

    if(!defined($objects{$vnum})) {
	printf STDERR "Non-existant obj in zone: $d\n", $vnum;
	printf STDERR "\tat: " . $line;
    } elsif(!defined($oused{$vnum}) || $oused{$vnum} != $zone) {
	$oused{$vnum} = 1;
	$ozone{$vnum} = 1;
    }
}

sub reset_cmd {
    local	($zone, $line, $start, $end) = @_;

    print ZON $line;

    ( $cmd, @args ) = split(/[ \t\n]+/, $line);

    if($cmd =~ /[M]/) {
	&use_mob($zone, $args[1], $line);
	&room_check($args[3], $start, $end, $line);
    }
    if($cmd =~ /[C]/) {
	&use_mob($zone, $args[1], $line);
    }
    if($cmd =~ /[O]/) {
	&use_obj($zone, $args[1], $line);
	&room_check($args[3], $start, $end, $line);
    }
    if($cmd =~ /[PGE]/) {
	&use_obj($zone, $args[1], $line); 
    }
}

sub write_used {
    local	(*FILE, *needed, *items) = @_;

    foreach $key (sort {$a <=> $b} keys %needed) {
	if(defined($items{$key})) {
	    printf FILE "#%d\n", $key;
	    print  FILE $items{$key};
	}
    }
}

sub write_unused {
    local	(*FILE, $name, *needed, *items) = @_;

    foreach $key (sort {$a <=> $b} keys %items) {
	if(!$needed{$key}) {
	    printf FILE "#%d\n", $key;
	    print  FILE $items{$key};
	}
    }
}

sub end_zone {
    local	($line, $start, $end) = @_;

    print ZON $line;
    close ZON;

    $file = $basename . ".mob";
    open(MOB, ">" . $file) or die $file . ": $!\n";
    &write_used(*MOB, *mzone, *mobiles);
    close MOB;

    $file = $basename . ".obj";
    open(OBJ, ">" . $file) or die $file . ": $!\n";
    &write_used(*OBJ, *ozone, *objects);
    close OBJ;

    $file = $basename . ".shp";
    open(SHOP, ">" . $file) or die $file . ": $!\n";
    &write_used(*SHOP, *mzone, *shops);
    close SHOP;
}

if ( $ARGV[0] ) {
    $tinyworld = $ARGV[0];
} else {
    $tinyworld = "../tinyworld";
}

&load_diku("$tinyworld.obj", *objects);
&load_diku("$tinyworld.mob", *mobiles);
&load_diku("$tinyworld.wld", *rooms);
&load_diku("$tinyworld.shp", *shops);

open(ZONE, "$tinyworld.zon") or die "Can't open $tinyworld.zon: $!\n";

while (<ZONE>) {
    if(/^\#(\d+)$/) {			# start of new zone
	$number = $1;			# save zone number

	$name = <ZONE>;			# get zone name
	$name =~ s/[~\n]//g;		# get rid of the newline and ~

	($end, $period, $flags) = split(/[ \t\n]+/, <ZONE>);

	&start_zone($number, $name, $start, $end, $period, $flags);
    } elsif (/^S$/) {			# end of zone command
	&end_zone($_, $start, $end);
	$start = $end + 1;
    } else {
	&reset_cmd($name, $_, $start, $end);
    }
}

close(ZONE);

open(FILE, ">system.obj") or die "system.obj: $!\n";
&write_unused(*FILE, "objects", *oused, *objects);
close(FILE);

open(FILE, ">system.mob") or die "system.mob: $!\n";
&write_unused(*FILE, "mobiles", *mused, *mobiles);
close(FILE);

open(FILE, ">system.shp") or die "system.shp: $!\n";
&write_unused(*FILE, "shops", *mused, *shops);
close(FILE);

