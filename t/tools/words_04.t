#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

use Modern::Perl;

# check non-standard words

run_ok("forth -e WORDS > ${test}.out");
my @words = split( ' ', path("${test}.out")->slurp );
note "Implemented ", scalar(@words), " words: @words";

my %words;
$words{$_} = 1 for @words;

my %not_standard_words = %words;
@ARGV = <t/Forth2012-words.txt>;
while (<>) {
    next unless /[0-9.]+\s+(\S+).*?([A-Z]+.*)/;
    my ( $chapter, $word, $reading, $wordset ) = split( /\t/, $_ );
    for ( $chapter, $word, $reading, $wordset ) {
        s/^\s+//;
        s/\s+$//;
    }
    delete $not_standard_words{$word};
}

note "Non-standard words: ", join( ' ', sort keys %not_standard_words );

# check not-documented words of the non-standard ones
@ARGV = <README.md>;
my %not_documented_words = %not_standard_words;
while (<>) {
    next unless /^##\s+(\S+)/;
    my $word = $1;
    delete $not_documented_words{$word};
}
my @not_documented_words = sort keys %not_documented_words;
ok @not_documented_words == 0, "Not documented words: @not_documented_words";

unlink_testfiles();
done_testing();
