#!/usr/bin/perl 
###########################################################################
# File: dg-to-don.zon.pl
#
# Usage: Convert a DG zone file to a DoN zone file
#
# Created: 3/17/97 by Eric Green
###########################################################################

unless (open(NEWZON, ">new.zon")) {
    die "Unable to open new.zon for writing.\n";
}

# handle the header
$zone = <>;
print NEWZON $zone;
$name = <>;
print NEWZON $name;
$access = <>; # throw away access list
$stats = <>;
@a = split(/ /, $stats);
print NEWZON "$a[0] $a[1] $a[2]\n"; # realm and start room are lost.

# handle the zone commands
while (<>) {
    if (/^[S\$]/) {
	last;
    }

    chop;
    @a = split(/ /);
    
    if (@a[0] eq 'M' ||
	@a[0] eq 'O' ||
	@a[0] eq 'P' ||
	@a[0] eq 'G' ||
	@a[0] eq 'D' ||
	@a[0] eq 'T' ||
	@a[0] eq '*') {
	print NEWZON "$_\n";
    }
    elsif (@a[0] eq 'H')
    {
	# DoN lacks Hide... convert to normal load
	print NEWZON "O $a[1] $a[2] $a[3] $a[4]";
	s/^\S+\s+\S+\s+\S+\s+\S+\s+\S+//;
	if ($_) {
	    print NEWZON "$_";
	}
	print NEWZON "\n";
    }
    elsif (@a[0] eq 'E')
    {
	# Have to translate wear locations
	if ($a[4] < 10) {
	    $a[4]++;
	}
	else
	{
	    $a[4] += 2;
	}

	print NEWZON "E $a[1] $a[2] $a[3] $a[4]";
	s/^\S+\s+\S+\s+\S+\s+\S+\s+\S+//;
	if ($_) {
	    print NEWZON "$_";
	}
	print NEWZON "\n";
    }
    elsif (@a[0] eq 'R')
    {
	# DoN uses X instead of R
	print NEWZON "X";
	s/^\S+//;
	print NEWZON "$_\n";
    }
    elsif (@a[0] eq '%')
    {
	# DoN uses slightly different syntax
	print NEWZON "P $a[1] 100 $a[2]";
	s/^\S+\s+\S+\s+\S+//;
	if ($_) {
	    print NEWZON "$_";
	}
	print NEWZON "\n";
    }
    else
    {
	print STDERR "Unknown zone command: $_\n";
    }
}

print NEWZON "S\n\$~\n";
close(NEWZON);
