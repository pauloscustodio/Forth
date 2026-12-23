#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

use Modern::Perl;

# check that all words are tested

run_ok("forth -e WORDS > ${test}.out");
my @words = split( ' ', path("${test}.out")->slurp );
note "Implemented ", scalar(@words), " words: @words";

my %words;
$words{$_} = 1 for @words;

# check not-tested words
my %untested = %words;
@ARGV = <t/*/*.t>;
while (<>) {
    next unless /^note ['"]Test (.*)['"];/;
    my $word = $1;
    $word =~ s/\\\\/\\/;
    ok exists $words{$word}, "$word tested";
    delete $untested{$word};
}

ok %untested == 0, "all words tested";
for ( sort keys %untested ) {
    diag "$_ not tested";
}

unlink_testfiles();
done_testing();
