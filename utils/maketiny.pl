#!/usr/bin/perl

$tinyworld = "tinyworld";
$zones = "zones/";

sub target {
    local (*FILE, $name) = @_;

    if(defined(FILE)) { close FILE; }
	
    open FILE, ">>" . $name or die $name . ": $!\n";
}

sub terminate {
    local (*FILE, $file) = @_;
    
    &target(FILE, $file);

    print FILE "\$~\n";
}

unlink "$tinyworld.wld";
unlink "$tinyworld.mob";
unlink "$tinyworld.obj";
unlink "$tinyworld.zon";
unlink "$tinyworld.shp";

while(<>) {
    $base = $_;
    $base =~ s/\n//g;
    $base =~ s/[ \t].*//g;

    if($base !~ /^\#/) {
	$base = $zones . $base;

	open AREA, $base . ".are" or die $base . ".are: $!\n";

	print $base . ".are";

	while (<AREA>) {
	    if(/^\#ROOMS$/) {
		&target(*OUTPUT, "$tinyworld.wld");
	    }
	    elsif(/^\#MOBILES$/) {
		&target(*OUTPUT, "$tinyworld.mob");
	    }
	    elsif(/^\#OBJECTS$/) {
		&target(*OUTPUT, "$tinyworld.obj");
	    }
	    elsif(/^\#ZONE$/) {
		&target(*OUTPUT, "$tinyworld.zon");
	    }
	    elsif(/^\#SHOPS$/) {
		&target(*OUTPUT, "$tinyworld.shp");
	    }
	    elsif(/^\#LAYOUT$/) {
		&target(*OUTPUT, "/dev/null");
	    }
	    elsif(!defined(OUTPUT)) {
		print $_;
	    } else {
		print OUTPUT $_;
	    }
	}

	print "\n";

	close AREA;
    }
}

&terminate(*OUTPUT, "$tinyworld.wld");
&terminate(*OUTPUT, "$tinyworld.obj");
&terminate(*OUTPUT, "$tinyworld.zon");
&terminate(*OUTPUT, "$tinyworld.mob");
&terminate(*OUTPUT, "$tinyworld.shp");
