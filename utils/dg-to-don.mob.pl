#!/usr/bin/perl 
###########################################################################
# File: dg-to-don.mob.pl
#
# Usage: Convert a DG mob file to a DoN mob file
#
# Created: 3/17/97 by Eric Green
###########################################################################

unless (open(NEWMOB, ">new.mob")) {
    die "Unable to open new.mob for writing.\n";
}

while (<>) {
    if (/^\#/) {
	$mob_number = $_;
	chop($mob_number);
	if (/\#99999/) {
	    last;
	}

	$name = &fread_string;
	$short_descr = &fread_string;
	$long_descr = &fread_string;
	$descr = &fread_string;
	
	$_ = <>;
	($mob_flags, $aff_flags, $align, $type) = split(/ /);

	# only type used is S
	$_ = <>;
	chop;
	@a = split(/ /);
	($level, $hitroll, $armor, $hits, $damage) = @a;

	if ($#a > 4) {
	    print STDERR "Warning: Mob $mob_number ($name) has extra attacks not supported by DoN.\n";
	}

	$_ = <>;
	chop;
	@a = split(/ /);
	if ($#a < 3) {
	    ($gold, $exp, $race, $class) = (@a, -1);
	} elsif ($#a < 2) {
	    ($gold, $exp, $race, $class) = (@a, -1, -1);
	} else {
	    ($gold, $exp, $race, $class) = @a;
	}

	$_ = <>;
	chop;
	@a = split(/ /);
	$asize = $#a;
	($position, $def_pos, $sex) = @a;
	$att_type = -1;
	$attacks = 1;
	if ($asize > 2) {
	    $att_type = $a[3];
	}
	if ($asize > 3) {
	    $attacks = $a[4];
	}
	if ($asize > 5) {
	    $attacks += $a[6];
	}
	if ($asize > 7) {
	    $attacks += $a[7];
	}

	$i = 0;
	$#triggers = 0;
	$mount = 0;
	$proc = 0; # dg only supports one proc/mob
	while (<>) {
	    if (/^S/) {
		last;
	    }
	    if (/^M/) {
		$mount = 1;
	    }
	    if (/^P/) {
		$proc = &fread_string;
		$proc =~ s/\s$//; # chop off trailing white spaces
	    }
	    if (/^T/) {
		$triggers[$i++] = &fread_string;
	    }
	}

	
	# The above should have read one mob.
	# now we must write it to the new mobfile.

	print NEWMOB <<EOF;
$mob_number
$name~
$short_descr~
$long_descr~
$descr~
EOF

	print NEWMOB &conv_mobflags($mob_flags) . " " . &conv_affflags($aff_flags) . " $align ";
	if ($attacks > 1) {
	    print NEWMOB "A " . ($attacks - 1) . "\n";
	} else {
	    print NEWMOB "S\n";
	}

	print NEWMOB "$level $hitroll $armor $hits $damage\n";

	if ($race != -1) {
	    print NEWMOB "-1 $gold $exp " . &conv_race($race) . "\n";
	} else {
	    print NEWMOB "$gold $exp\n";
	}

	$immune = 0;
	if ($mob_flags & (1 << 13)) {
	    $immune |= (1 << 11);
	}
	if ($mob_flags & (1 << 15)) {
	    $immune |= (1 << 10);
	}

	if ($immune) {
	    print NEWMOB "$position $def_pos " . ($sex + 3) . " 0 $immune 0\n";
	} else {
	    print NEWMOB "$position $def_pos $sex\n";
	}

	if ($proc) {
	    print NEWMOB "P\n$proc\n";
	}

	if ($class != -1 && $class != 4) {
	    print NEWMOB "P\n" . &class_proc($class) . "\n";
	}

    } else {
	print NEWWLD "$_";
    }
}

print NEWMOB "\$~\n";

close(NEWMOB);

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

    $buf =~ s/~\s$//;
    $buf;
}


sub conv_mobflags {
    local($flags) = $_[0];

    # these DG flags have no equiv
    $flags &= ~(1 << 4);  # MOB_AWARE
    $flags &= ~(1 << 8);  # MOB_HELPER_RACE
    $flags &= ~(1 << 9);  # MOB_UNUSED0
    $flags &= ~(1 << 10); # MOB_AGGR_NEUTRAL
    $flags &= ~(1 << 11); # MOB_MEMORY
    $flags &= ~(1 << 12); # MOB_HELPER
    $flags &= ~(1 << 13); # MOB_NOCHARM
    $flags &= ~(1 << 14); # MOB_NOSUMMON
    $flags &= ~(1 << 15); # MOB_NOSLEEP
    $flags &= ~(1 << 16); # MOB_NOBASH
    $flags &= ~(1 << 17); # MOB_NOBLIND

    # if a mount, add ACT_STEED
    if ($mount) {
	$flags |= (1 << 21);
    }

    $flags;
}

sub conv_affflags {
    local($flags) = $_[0];

    # these DG flags have no equiv
    $flags &= ~(1 << 9);  # AFF_ENCHANTED_ARMOR
    $flags &= ~(1 << 12); # AFF_PROTECT_EVIL
    $flags &= ~(1 << 13); # AFF_PROTECT_GOOD
    $flags &= ~(1 << 15); # AFF_NOTRACK
    $flags &= ~(1 << 16); # AFF_LIGHT
    $flags &= ~(1 << 17); # AFF_REGENERATION

    # fly -> fly
    if ($_[0] & (1 << 2)) {
	$flags &= ~(1 << 3);
	$flags |= (1 << 11);
    }

    # night vision -> true sight
    if ($_[0] & (1 << 6)) {
	$flags &= ~(1 << 6);
	$flags |= (1 << 25);
    }

    # infravision -> infravision
    if ($_[0] & (1 << 10)) {
	$flags &= ~(1 << 10);
	$flags |= (1 << 15);
    }

    # poison -> poison
    if ($_[0] & (1 << 11)) {
	$flags &= ~(1 << 11);
	$flasg |= (1 << 12);
    }

    # sleep -> sleep
    if ($_[0] & (1 << 14)) {
	$flags &= ~(1 << 14);
	$flags |= (1 << 17);
    }

    # sneak -> sneak
    if ($_[0] & (1 << 18)) {
	$flags &= ~(1 << 18);
	$flags |= (1 << 19);
    }

    # hide -> hide
    if ($_[0] & (1 << 19)) {
	$flags &= ~(1 << 19);
	$flags |= (1 << 20);
    }

    # berserk -> berserk
    if ($_[0] & (1 << 20)) {
	$flags &= ~(1 << 20);
	$flags |= (1 << 9);
    }

    # charm -> charm
    if ($_[0] & (1 << 21)) {
	$flags &= ~(1 << 21);
	$flags |= (1 << 22);
    }

    # silence -> silence
    if ($_[0] & (1 << 22)) {
	$flags &= ~(1 << 22);
	$flags |= (1 << 21);
    }

    return $flags;
}

sub class_proc {
    if ($_[0] == 0 || $_[0] == 1) {
	return "generic_mage";
    } elsif ($_[0] == 2) {
	return "generic_thief";
    } elsif ($_[0] == 3) {
	return "generic_warrior";
    }
}

sub conv_race {
    if ($_[0] == 0) { return 15; }  # animal
    if ($_[0] == 1) { return 0; }   # human
    if ($_[0] == 2) { return 2; }   # elf
    if ($_[0] == 3) { return 2; }   # dwarf
    if ($_[0] == 4) { return 41; }  # patryn
    if ($_[0] == 5) { return 42; }  # sartan
    if ($_[0] == 6) { return 44; }  # patsar
    if ($_[0] == 7) { return 24; }  # dragon
    if ($_[0] == 8) { return 43; }  # tytan
    if ($_[0] == 9) { return 25; }  # lazar
    if ($_[0] == 10) { return 50; } # serpent
    if ($_[0] == 11) { return 13; } # carivore
    if ($_[0] == 12) { return 14; } # herivore
    if ($_[0] == 13) { return 15; } # mammal
    if ($_[0] == 14) { return 10; } # avian
    if ($_[0] == 15) { return 11; } # fish
    if ($_[0] == 16) { return 8; }  # reptile
    if ($_[0] == 17) { return 9; }  # insect
}
