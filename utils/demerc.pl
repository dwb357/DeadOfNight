#!/usr/bin/perl

$basename = "unnamed";

while(<>) {
    chop;
    if(/^\#AREA/) {
	do_area($_);
    } elsif(/^\#HELPS$/) {
	do_helps($_);
    } elsif(/^\#MOBILES$/) {
	do_mobiles($_);
    } elsif(/^\#OBJECTS$/) {
	do_objects($_);
    } elsif(/^\#ROOMS$/) {
	do_rooms($_);
    } elsif(/^\#RESETS$/) {
	do_resets($_);
    } elsif(/^\#SHOPS$/) {
	do_shops($_);
    } elsif(/^\#SPECIALS/) {
	do_specials($_);
    } elsif(/^\#\$$/) {
	do_done($_);
    } elsif(/^[^ \t]+$/) {
	do_error($_);
    }
}

sub do_area {
    my ( $fields ) = $@;
    $fields =~ s/^[^ \t]*[ \t]+//;
    $fields =~ s/[ \t]*~$//;
    print "Area: $fields\n";
    $basename = $ARGV;
    $basename =~ s/.are$//;
}

sub do_helps {
    print "WARNING: Don't do no help section.  #HELPS ignored\n";

  LOOP:
    while(<>) {
	my $vnum;
	next LOOP if /^$/;
	last LOOP if /^0 \$~$/;

	$_ =~ /^(\d+)(.*)$/;

	string($2);
	string("");
    }
}

sub do_mobiles {
    print "Mobiles:\n";

    open OUT, ">$basename.mob" || die "$basename.mob: $!\n";

  LOOP:
    while(<>) {
	my $vnum;
	next LOOP if /^$/;

	if(/\#([0-9]+)$/) {
	    $vnum = $1;
	}
	else {
	    die "Syntax error at: \"<>\"\n";
	}
	last LOOP if $vnum == 0;

	print OUT "#$vnum\n";

	print OUT string("");	# Name
	print OUT string("");	# Action
	print OUT string("");	# View

	print OUT justify(string(""));	# Description

	my ($act, $flags, $align, $type) = split(/[ \t\n]+/, <>);
	if($type ne "S") {
	    die "Mob #$vnum has illegal typecode: $type\n";
	    }
	$act = fix_mob_act($vnum, $act);
	$flags = fix_mob_flags($vnum, $flags);
	printf OUT "%d %d %d %s\n", 
	$act, $flags, number($align), $type;

	my ($level, $hit, $arm, $hits, $dam) = split(/[ \t\n]+/, <>);
	($level, $hit, $arm, $hits, $dam) =
	    mob_std($level, $hit, $arm, $hits, $dam);
	printf OUT "%d %d %d %s %s\n",
	number($level), number($hit), number($arm), $hits, $dam;

	my ($gold, $exp) = split(/[ \t\n]+/, <>);
	printf OUT "0 0 %d %d\n", number($gold), number($exp);

	my ($pos, $def, $sex) = split(/[ \t\n]+/, <>);
	if($pos >= 8) { $pos = 7; }
	if($def >= 8) { $def = 7; }
	print OUT "$pos $def $sex\n";
    }

    print OUT "\$~\n";
    close OUT;
}

sub mob_std {
    my ($level, $hit, $arm, $hits, $dam) = @_;

    $hit = 21 - $level;
    $arm = 21 - $level;

    if($level == 1) {
	$dam = "1d3";
	$hits = "1d4";
    } elsif($level == 2) {
	$dam = "1d4";
	$hits = "2d5";
    } elsif($level == 3) {
	$dam = "1d6";
	$hits = "3d6";
    } elsif($level == 4) {
	$dam = "1d8";
	$hits = "4d7";
    } elsif($level == 5) {
	$dam = "1d8+1";
	$hits = "5d8";
    } else {
	$hits = .7322 * $level * $level + 2.5506 * $level - 11.934;
	$hits = $level . "d8+" . int($hits - $level * 4.5);

	$dam = int(($level + 9) / 10);
	$dam = $dam . "d8+" . int($level - ($dam * 4.5));
    }

    ($level, $hit, $arm, $hits, $dam);
}

sub fix_mob_act {
    my ($vnum, $bits ) = @_;
    $bits = number($bits);

    # turn off the bits that aren't valid on merc
    $bits &= (1|2|32|64|128|256|512|1024);

    # turn off the bits we don't support
    $bits &= obs_bits($vnum, $bits, (256, "PET",
				     512, "TRAIN",
				     1024, "PRACTICE"));

    # map replacement bits
    $bits = map_bits($bits, (1, 8));

    $bits;
}

sub fix_mob_flags {
    my ( $vnum, $bits ) = @_;
    $bits = number($bits);

    # turn off bits that aren't valid for merc
    $bits &= ~(64|2048|16384|0xffe00000);

    # turn off bits that don't map
    $bits = obs_bits($vnum, $bits, (4, "DETECT_EVIL",
				    16, "DETECT_MAGIC",
				    32, "DETECT_HIDDEN",
				    256, "FAERIE_FIRE",
				    512, "INFRARED",
				    8192, "PROTECT",
				    1048576, "PASS_DOOR"));

    # map replacement bits
    $bits = map_bits($bits, ( 32768,  0x80000, 
			      65536, 0x100000,
			     262144, 0x400000,
			     524288,    0x800));
    
    $bits;
}

sub do_objects {
    print "Objects:\n";

    open OUT, ">$basename.obj" || die "$basename.obj: $!\n";

  LOOP:
    while(<>) {
	my $vnum;
	next LOOP if /^$/;

	if(/\#([0-9]+)$/) {
	    $vnum = $1;
	}
	else {
	    die "Syntax error (vnum=$vnum) at: \"$_\"\n";
	}
	last LOOP if $vnum == 0;

	print OUT "#$vnum\n";	# VNUM

	print OUT string("");	# Name
	print OUT string("");	# Action
	print OUT string("");	# View
	print OUT string("");	# Description

	my ($type, $flags, $wear) = split(/[ \t\n]+/, <>);
	my ($v0, $v1, $v2, $v3) = split(/[ \t\n]+/, <>);

	($flags, $rest) = fix_obj_flags($vnum, $flags);
	($type, $v0, $v1, $v2, $v3) = fix_obj_type($vnum, $type,
						   $v0, $v1, $v2, $v3);
	$wear = fix_obj_wear($vnum, $wear);

	printf OUT "%d %d %d %d\n", $type, $flags, $wear, $rest;
	printf OUT "%d %d %d %d\n", $v0, $v1, $v2, $v3;

	my ($w, $v, $r) = split(/[ \t\n]+/, <>);
	printf OUT "%d %d %d\n", $w, $v, $r;

      EXTRA: while(<>) {
	  if(/^A$/) {
	      my ($type, $val) = fix_obj_apply($vnum, split(/[ \t\n]+/, <>));
	      print OUT "A\n$type $val\n";
	  } elsif(/^E$/) {
	      print OUT string("");
	      print OUT string("");
	  } elsif(/^\#/) {
	      redo LOOP;
	  } else {
	      die "Illegal extra (vnum=$vnum) at: \"$_\"\n";
	  }
      }
    }

    print OUT "\$~\n";

    close OUT;
}

sub fix_obj_flags {
    my ($vnum, $flags) = @_;
    my $rest = 0;

    # first turn off non-merc flags
    $flags &= 0x3fff;

    # turn off flags that don't map
    $flags = obs_bits($vnum, $flags, (4, "DARK",
				      8, "LOCK",
				      16, "EVIL",
				      4096, "NOREMOVE",
				      8192, "INVENTORY"));

    # split the restrictions out of flags
    ($flags, $rest) = split_bits($flags, (512, 0x80000000,
					  1024, 0x40000000,
					  2048, 0x20000000));
				 
    ($flags, $rest);
}

sub fix_obj_type {
    my ($vnum, $type, $v0, $v1, $v2, $v3) = @_;

    if($type == 12) {
	print "WARNING: furniture to trash vnum=$vnum\n";
	$type = 13;
    } elsif($type == 11 || $type == 14 || $type == 16 ||
	    $type == 21 || $type > 26) {
	print "WARNING: unused($type) to trash vnum=$vnum\n";
	$type = 13;
    } elsif($type == 23 || $type == 24) {
	$type = 15;
	$v3 = 1;
    } elsif($type == 25) {
	$type = 17;
    } elsif($type == 26) {
	print "WARNING: pill to potion vnum=$vnum\n";
	$type = 10;
    }

    if($type == 13) {
	$v0 = $v1 = $v2 = $v3 = 0;
    } elsif($type == 2 || $type == 10) {
	$v1 = fix_spell($vnum, $v1);
	$v2 = fix_spell($vnum, $v2);
	$v3 = fix_spell($vnum, $v3);
    } elsif($type == 3 || $type == 4) {
	$v3 = fix_spell($vnum, $v3);
    } elsif($type == 5) {
	print "WARNING: set damage on weapon vnum=$vnum\n";
	$v0 = 0;
	$v1 = 1;
	$v2 = 8;
	$v3 = fix_damtype($vnum, $v3);
    } elsif($type == 9) {
	print "WARNING: set armor vnum=$vnum\n";
	$v0 = 10;
	$v1 = 10;
    }

    ($type, $v0, $v1, $v2, $v3);
}

sub fix_spell {
    my ($vnum, $spell) = @_;

    if($spell == 26) {		# fireball
	$spell = 5;		# burning hands
    } elsif($spell == 0 ||	# none
	    $spell == 35 ||	# remove curse
	    $spell == 43) {	# cure poison
	# these are all right
    } else {
	print "WARNING: Unknown spell \#$spell vnum=$vnum\n";
    }

    $spell;
}

sub fix_damtype {
    my ($vnum, $type) = @_;

    $type = (0, 3, 10, 3, 5, 6, -6, 1, 8, -9, 6, 2, -12)[$type];

    if($type < 0) {
	print "WARNING: illegal damage set to punch vnum=$vnum\n";
	$type = 0;
    }

    $type;
}

sub fix_obj_wear {
    my ($vnum, $wear) = @_;

    $wear;
}

sub fix_obj_apply {
    my ($vnum, $type, $val) = @_;
    ($type, $val);
}

sub do_rooms {
    print "Rooms:\n";

    open OUT, ">$basename.wld" || die "$basename.wld: $!\n";

  LOOP: 
    while(<>) {
	my $vnum;
	next LOOP if /^$/;

	if(/\#([0-9]+)$/) {
	    $vnum = $1;
	}
	else {
	    die "Syntax error (vnum=$vnum) at: \"$_\"\n";
	}
	last LOOP if $vnum == 0;

	print OUT "#$vnum\n";	# VNUM

	print OUT string("");	# Name
	print OUT justify(string(""));	# Description

	my ($area, $flags, $type) = split(/[ \t\n]+/, <>);
	$flags = fix_room_flags($vnum, $flags);
	$type = fix_room_type($vnum, $type);

	if($flags & 256) {
	    printf OUT "%d %d %d 1\n", 0, $flags, $type;
	} else {
	    printf OUT "%d %d %d\n", 0, $flags, $type;
	}

      EXTRA:
	while(<>) {
	    if(/^E$/) {
		print OUT "E\n";
		print OUT string("");
		print OUT string("");
	    } elsif(/^D([0-9]+)$/) {
		print OUT "D$1\n";
		print OUT string("");
		print OUT string("");
		my ($lock, $key, $targ) = split(/[ \t\n]+/, <>);
		$lock = fix_room_lock($vnum, $lock);
		printf OUT "%d %d %d\n", $lock, $key, $targ;
	    } elsif(/^S$/) {
		print OUT "S\n";
		last EXTRA;
	    } else {
		die "Syntax error (vnum=$vnum) at: \"$_\"\n";
	    }
	}
    }

    print OUT "\$~\n";

    close OUT;
}

sub fix_room_flags {
    my ($vnum, $flags) = @_;

    # clear non-merc bits
    $flags &= (1|4|8|512|1024|2048|4096|8192);

    # clear non-mappable bits
    $flags = obs_bits($vnum, $flags, (4096, "PET_SHOP"));

    # map the rest as appropriate
    $flags = map_bits($flags, ((1024, 16|32|2048),
			       (2048, 256),
			       (8192, 16384)));

    $flags;
}

sub fix_room_type {
    my ($vnum, $type) = @_;

    if($type < 0 || $type > 10 || $type == 8) {
	print "WARNING: Invalid room type: $type (vnum=$vnum)\n";
	$type = 0;
    } else {
	$type = ( 0, 1, 2, 3, 4, 5, 6, 7, 0, 8, 10)[$type];
    }

    $type;
}

sub fix_room_lock {
    my ($vnum, $lock) = @_;
    if($lock < 0 || $lock > 2) {
	print "WARNING: Illegal lock state (vnum=$vnum)\n";
	$lock = 0;
    }
    $lock;
}

sub do_resets {
    print "Resets:\n";

    open OUT, ">$basename.zon" || die "$basename.zon: $!\n";

    print OUT "#1\n";
    print OUT "$basename~\n";
    print OUT "0 60 2\n";

    print "WARNING:  Don't forget to set name and reset info in .zon\n";

  LOOP: 
    while(<>) {
	last LOOP if /^S$/;
	next LOOP if /^$/;

	if(/^\*.*$/) {
	    print OUT "$_";
	} elsif(/^([MOP])\s+(\d)\s+(\d+)\s+(\d+)\s+(\d+)\s+(.*)/) {
	    printf OUT "%s %d %5d %5d %5d\t%s\n", $1, $2, $3, $4, $5, $6;
	} elsif(/^G\s+(\d)\s+(\d+)\s+(\d+)\s+(.*)/) {
	    printf OUT "G %d %5d %5d\t\t%s\n", $1, $2, $3, $4;
	} elsif(/^E\s+(\d)\s+(\d+)\s+(\d+)\s+(.*)/) {
	    my $loc = fix_wear_loc($4);
	    printf OUT "E %d %5d %5d %5d\t%s\n", $1, $2, $3, $loc, $5;
	} elsif(/^D\s+(\d)\s+(\d+)\s+(\d+)\s+(.*)/) {
	    printf OUT "D %d %5d %5d %5d\t%s\n", $1, $2, $3, $4, $5;
	} elsif(/^R\s+(\d)\s+(\d+)\s+(\d+)\s+(.*)/) {
	    print "WARNING: Undefined zone cmd R\n";
	} elsif(/^S$/) {
	    last LOOP;
	} else {
	    print "WARNING: Unknown zone cmd $_";
	}
    }

    print OUT "S\n";

    close OUT;
}

sub fix_wear_loc {
    my ($wear) = @_;

    if($wear < 0 || $wear > 17) {
	print "WARNING: Illegal wear location $wear\n";
	$wear = 0;
    } else {
	$wear = (17, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
		 17, 12, 13, 14, 15, 16, 17)[$wear];
    }

    $wear;
}

sub do_shops {
    print "Shops:\n";

    open OUT, ">$basename.shp" || die "$basename.shp: $!\n";

  LOOP: 
    while(<>) {
	next LOOP if /^$/;
	last LOOP if /^0$/;

	my ($k,
	    $t0, $t1, $t2, $t3, $t4,
	    $pbuy, $psell, $op, $clo) = split(/\s+/, $_);

	print OUT "#\n";

	print OUT "0\n0\n0\n0\n0\n";

	$pbuy /= 100.;
	$psell /= 100.;
	print OUT "$pbuy\n$psell\n";

	print OUT "$t0\n$t1\n$t2\n$t3\n$t4\n";

	print OUT "Sorry %s, I'm fresh out of stock.~\n";
	print OUT "I might if you had it!~\n";
	print OUT "Sorry %s, but I don't deal in those.~\n";
	print OUT "Come back later, maybe I'll have money then.~\n";
	print OUT "You can't afford it!~\n";
	print OUT "Thanx %s, for %d it's yours.~\n";
	print OUT "Thanx %s, here's %d coins.~\n";

	print OUT "0\n0\n";	# tempers

	print OUT "$k\n";

	print OUT "0\n0\n";	# with who (notused) and room

	print OUT "$op\n$clo\n$op\n$clo\n"; # hours
    }

    print "WARNING: Set shop keepers producing and room fields\n";
    print "WARNING: Double-check shop keepers item type fields\n";

    print OUT "\$\n";

    close OUT;
}

sub do_specials {
    print "Specials:\n";

    print "WARNING: Talk do an imp about special procs\n";

  LOOP: 
    while(<>) {
	last LOOP if /^S$/;
	next LOOP if /^$/;
    }
}

sub do_done {
}

sub do_error {
    print "Error: Text out of section: $_\n";
}

sub number {
    my ( $text ) = @_;

    $text =~ s/\|/+/g;

    eval($text);
}

sub string {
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

sub map_bits {
    local ($out, @map) = @_;

    while ($from = shift(@map)) {
	$to = shift(@map);
	if($out & $from) {
	    $out &= ~$from;
	    $out |= $to;
	}
    }

    $out;
}

sub obs_bits {
    local ($vnum, $in, @map) = @_;
    
    while($bit = shift(@map)) {
	$key = shift(@map);
	if($in & $bit) {
	    print "WARNING: Obsolete bit removed: $key vnum=$vnum\n";
	    $in &= ~$bit;
	}
    }

    $in;
}

sub split_bits {
    local ($old, @map) = @_;
    local $new;

    while($from = shift(@map)) {
	$to = shift(@map);
	if($old & $from) {
	    $new |= $to;
	    $old &= ~$from;
	}
    }

    ($old, $new);
}

sub justify {
    local ($old) = @_;

    $old =~ s/~$//m;

    open FMT, "|fmt > TEMP";
    print FMT "$old";
    close FMT;

    my $new;
    open TEMP, "TEMP";
    while(<TEMP>) {
	$new = $new . $_;
    }

    unlink "TEMP";

    $new =~ s/\n$//s;
    $new = "  " . $new . "~\n";
    $new =~ s/\n\n/\n  /sg;

    $new;
}
