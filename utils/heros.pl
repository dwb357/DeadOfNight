#!/usr/bin/perl -w

sub max {
    my $m = -1;
    my $i = -1;

    foreach $i (@_) {
	if($i > $m) {
	    $m = $i;
	}
    }

    $m;
}

open LIST, "list|" || die "Can't execute list: $!\n";
open SORT, "|sort -rn" || die "Can't execute sort: $!\n";

while (<LIST>) {
    $line = $_;
    chop $line;
    if($line =~ /< *(.*) *>/) {
	@levels = split(/[ \t]+/, $1);
	$max = max(@levels);
	if($max > 50) {
	    printf SORT "%3d  %s\n", $max, $line;
	}
    }
}

close LIST;
close SORT;
