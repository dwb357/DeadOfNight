#!/usr/bin/perl
###########################################################################
# File: dg-to-don.wld.pl
#
# Usage: Convert a DG wld file to a DoN world file
#
# Created: 12/2/96 by Eric Green
###########################################################################

unless (open(NEWWLD, ">new.wld")) {
    die "Unable to open new.wld for writing.\n";
}

while (<>) {
    if (/^\#/) {
	$room_number = $_;
	chop($room_number);
	if (/\#99999/) {
	    last;
	}

	print NEWWLD $_;	# room number

	$str = &fread_string;
	print NEWWLD $str;	# room name
	if ($str =~ /^\$~$/) {
	    last;
	}
	$str = &fread_string;
	print NEWWLD $str;	# room description

	@a = split(/ /, <>);
	($a0, $i, $a1, @a) = (@a);
	$j = &conv_rflags($i, $room_number);	# room flags;
	$k = &conv_sector($a1);
	$str = "$a0 $j $k";
	$str =~ s/\s*$//;
	print NEWWLD "$str\n";

	while (<>) {

	    if (/D/) {
		print NEWWLD $_;
		print NEWWLD &fread_string;
		$str = &fread_string;
		print NEWWLD $str;

		# add the secret flag if secret
		@b = split(/ /, <>);
		($i, @b) = (@b);
		
		print NEWWLD &conv_door($i) . " @b";

	    } elsif (/E/) {
		print NEWWLD "$_";
		print NEWWLD &fread_string;
		print NEWWLD &fread_string;
	    } elsif (/P/) {
		print NEWWLD "P\n";
		print NEWWLD &fread_string . "\n";
	    } elsif (/^\s+$/) {
		next;
	    } elsif (/S/) {
		print NEWWLD $_;
		last;
	    } else {
		print STDERR "ERROR in room $room_number\n";
		exit;
	    }
	}

    } else {
	print NEWWLD "$_";
    }
}

close(NEWWLD);

sub fread_string {
    local($buf);
    $buf = "";

    while (<>) {
	if (/^\$~$/) {	# end of file marker
	    $buf = $_;
	    last;
	} else {
	    $buf .= $_;
	    if ($buf =~ /~/) {
		last;
	    }
	}
    }
    
    $buf;
}


sub conv_rflags {
    local($flags) = $_[0];

    # soundproof -> silence
    if ($_[0] & (1 << 5)) {
	$flags &= ~(1 << 5);
	$flags |= (1 << 10);
    }
    
    # notrack -> NONE
    if ($_[0] & (1<<6)) {
	$flags &= ~(1<<6);
    }

    # Godroom -> immort room
    if ($_[0] & (1<<10)) {
	$flags &= ~(1<<10);
	$flags |= (1<<12)
    }

    $flags;
}

sub conv_door {
    local($flags) = $_[0];

    # pickproof -> pickproof
    if ($_[0] & (1<<3)) {
	$flags &= ~(1<<3);
	$flags |= (1<<5);
    }

    # secret -> secret
    if ($_[0] & (1<<4)) {
	$flags &= ~(1<<4);
	$flags |= (1<<3);
    }
}

sub conv_sector {
    local($sector) = $_[0];

    if ($_[0] == 8) {
	$sector = 9;
    }
    elsif ($_[0] == 9) {
	$sector = 8;
    }

    $sector;
}
