#!/usr/bin/perl
###########################################################################
# File: dg-to-don.obj.pl
#
# Usage: Convert a DG obj file to a DoN obj file
#
# Created: 3/17/97 by Eric Green
###########################################################################

unless (open(NEWOBJ, ">new.obj")) {
    die "Unable to open new.obj for writing.\n";
}

$_ = <>;
while (1) {
    if (/^\#/) {
	$number = $_;
	chop($number);
	if (/\#99999/) {
	    last;
	}

	$name = &fread_string;
	$short_descr = &fread_string;
	$descr = &fread_string;
	$action = &fread_string;
	
	$_ = <>;
	chop;
	($type, $extra, $wear) = split(/ /);

	$_ = <>;
	chop;
	($v0, $v1, $v2, $v3) = split(/ /);

	$_ = <>;
	chop;
	($weight, $cost, $rent) = split(/ /); # drop the optional timer field

	# ITEM_NORENT
	if ($extra & (1 << 2)) {
	    $rent = -1;
	}

	# ITEM_NOSELL
	if ($extra & (1 << 16)) {
	    $cost = 0;
	}	    

	print NEWOBJ "$number\n";
	print NEWOBJ "$name~\n";
	print NEWOBJ "$short_descr~\n";
	print NEWOBJ "$descr~\n";
	print NEWOBJ "$action~\n";
	print NEWOBJ &conv_type($type) . " " . &conv_extra($extra) . " " . &conv_wear($wear) . " " . &conv_restricts($extra) . "\n";
	print NEWOBJ "$v0 $v1 $v2 $v3\n";
	print NEWOBJ "$weight $cost $rent\n";

	while (<>) {
	    if (/^\#/)
	    {
		last;
	    }
	    elsif (/^\$/)
	    {
		last;
	    }
	    elsif (/^E/)
	    {
		print NEWOBJ "E\n";
		print NEWOBJ &fread_string . "~\n";
		print NEWOBJ &fread_string . "~\n";
	    }
	    elsif (/^A/)
	    {
		$_ = <>;
		chop;
		@a = split(/ /);
		
		$app = &conv_apply($a[0]);

		if ($app != -1) {
		    print NEWOBJ "A\n$app $a[1]\n";
		}
	    }
	    elsif (/^B/)
	    {
		# convert this to an APPLY_SPELL
		$_ = <>;

		print NEWOBJ "A\n29 " . &conv_affflags($_) . "\n";;
	    }
	    elsif (/^P/)
	    {
		$proc = &fread_string;
		$proc =~ s/\s$//; # chop off trailing white spaces

		print NEWOBJ "P\n$proc\n";
	    }
	    elsif (/^T/)
	    {
		# scarf triggers for now;
		&fread_string;
	    }
	}
    }
}

print NEWOBJ "\$~\n";

close(NEWOBJ);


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


sub conv_type {
    # fountain -> drink con
    if ($_[0] == 23) {
	return 17;
    }

    return $_[0];
}

sub conv_extra {
    local($flags) = $_[0];

    # these DG flags have no equiv
    $flags &= ~(1 << 0);  # ITEM_OLC
    $flags &= ~(1 << 2);  # ITEM_NORENT
    $flags &= ~(1 << 3);  # ITEM_NODONATE
    $flags &= ~(1 << 4);  # ITEM_NOINVIS
    $flags &= ~(1 << 9);  # ITEM_UNUSED0
    $flags &= ~(1 << 10); # ITEM_UNUSED1
    $flags &= ~(1 << 11); # ITEM_UNUSED2
    $flags &= ~(1 << 12); # ITEM_ANTI_MAGICIAN
    $flags &= ~(1 << 13); # ITEM_ANTI_ENCHANTER
    $flags &= ~(1 << 14); # ITEM_ANTI_THIEF
    $flags &= ~(1 << 15); # ITEM_ANTI_WARRIOR
    $flags &= ~(1 << 16); # ITEM_NOSELL
    $flags &= ~(1 << 19); # ITEM_HIDDEN

    # nopurge -> nopurge
    if ($_[0] & (1 << 17)) {
	$flags &= ~(1 << 17);
	$flags |= (1 << 9);
    }

    # two-hand -> two-handed
    if ($_[0] & (1 << 18)) {
	$flags &= ~(1 << 18);
	$flags |= (1 << 29);
    }

    $flags;
}


sub conv_wear {
    local($flags) = $_[0];

    # shield -> shield
    if ($_[0] & (1 << 9)) {
	$flags &= ~(1 << 9);
	$flags |= (1 << 13);
    }

    # about-> about
    if ($_[0] & (1 << 10)) {
	$flags &= ~(1 << 10);
	$flags |= (1 << 9);
    }

    # waist -> waiste
    if ($_[0] & (1 << 11)) {
	$flags &= ~(1 << 11);
	$flags |= (1 << 10);
    }

    # wrist -> wrist
    if ($_[0] & (1 << 12)) {
	$flags &= ~(1 << 12);
	$flags |= (1 << 11);
    }

    # wield -> onhand
    if ($_[0] & (1 << 13)) {
	$flags &= ~(1 << 13);
	$flags |= (1 << 12);
    }

    # hold -> offhand
    if ($_[0] & (1 << 14)) {
	$flags &= ~(1 << 14);
	$flags |= (1 << 13);
    }

    $flags;
}


sub conv_restricts {
    local($flags) = 0;

    # anti-mage
    if ($_[0] & (1 << 12)) {
	$flags |= (1 << 0); # mage
	$flags |= (1 << 6); # psi
    }

    # anti-enchanter
    if ($_[0] & (1 << 13)) {
	$flags |= (1 << 0); # mage
	$flags |= (1 << 6); # psi
    }

    # anti-thief
    if ($_[0] & (1 << 14)) {
	$flags |= (1 << 3); # thief
    }

    # anti-warrior
    if ($_[0] & (1 << 15)) {
	$flags |= (1 << 2); # warrior
	$flags |= (1 << 4); # paladin
	$flags |= (1 << 7); # ranger
	$flags |= (1 << 8); # shifter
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


sub conv_apply {
    local($apply) = $_[0];

    if ($_[0] == 6) { return -1; } # APPLY_CHA

    return $_[0];
}
