#!/usr/bin/perl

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

sub splitare {
    local ($name) = @_;

    unlink "$name.wld";
    unlink "$name.mob";
    unlink "$name.obj";
    unlink "$name.zon";
    unlink "$name.shp";
    unlink "$name.ext";

    open AREA, $name . ".are" or die $name . ".are: $!\n";

    print $name . ".are";

    while (<AREA>) {
	if(/^\#ROOMS$/) {
	    &target(*OUTPUT, "$name.wld");
	}
	elsif(/^\#MOBILES$/) {
	    &target(*OUTPUT, "$name.mob");
	}
	elsif(/^\#OBJECTS$/) {
	    &target(*OUTPUT, "$name.obj");
	}
	elsif(/^\#ZONE$/) {
	    &target(*OUTPUT, "$name.zon");
	}
	elsif(/^\#SHOPS$/) {
	    &target(*OUTPUT, "$name.shp");
	}
	elsif(/^\#LAYOUT$/) {
	    &target(*OUTPUT, "$name.ext");
	    print OUTPUT "#LAYOUT\n";
	}
	elsif(!defined(OUTPUT)) {
	    print $_;
	} else {
	    print OUTPUT $_;
	}
    }

    print "\n";

    close AREA;

    &terminate(*OUTPUT, "$name.wld");
    &terminate(*OUTPUT, "$name.obj");
    &terminate(*OUTPUT, "$name.zon");
    &terminate(*OUTPUT, "$name.mob");
    &terminate(*OUTPUT, "$name.shp");
    &terminate(*OUTPUT, "$name.ext");
}

foreach $file (@ARGV) {
    $file =~ s/\.are$//;

    &splitare($file);
}
