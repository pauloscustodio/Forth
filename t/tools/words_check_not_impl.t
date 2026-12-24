#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

use Modern::Perl;

# show ANS words that are not implemented

run_ok("forth -e WORDS > ${test}.out");
my @words = split( ' ', path("${test}.out")->slurp );
note "Implemented ", scalar(@words), " words: @words";

my %words;
$words{$_} = 1 for @words;

for (
    [ 'CORE' => 0 ],

    #    [ 'CORE EXT'         => 0 ],
    #    [ 'BLOCK'            => 0 ],
    #    [ 'BLOCK EXT'        => 0 ],
    #    [ 'DOUBLE'           => 0 ],
    #    [ 'DOUBLE EXT'       => 0 ],
    #    [ 'EXCEPTION'        => 0 ],
    #    [ 'EXCEPTION EXT'    => 0 ],
    #    [ 'FACILITY'         => 0 ],
    #    [ 'FACILITY EXT'     => 0 ],
    #    [ 'FILE'             => 0 ],
    #    [ 'FILE EXT'         => 0 ],
    #    [ 'FLOATING'         => 0 ],
    #    [ 'FLOATING EXT'     => 0 ],
    #    [ 'LOCAL'            => 0 ],
    #    [ 'LOCAL EXT'        => 0 ],
    #    [ 'MEMORY'           => 0 ],
    #    [ 'TOOLS'            => 0 ],
    #    [ 'TOOLS EXT'        => 0 ],
    #    [ 'SEARCH-ORDER'     => 0 ],
    #    [ 'SEARCH-ORDER-EXT' => 0 ],
    #    [ 'STRING'           => 0 ],
    #    [ 'STRING-EXT'       => 0 ]
    )
{
    my ( $wordset, $included ) = @$_;
    my $env_query = $wordset =~ s/ /-/gr;

    my @pending;
    @ARGV = <t/Forth2012-words.txt>;
    while (<>) {
        next unless /[0-9.]+\s+(\S+).*?([A-Z]+.*)/;
        my ( $chapter, $word, $reading, $word_wordset ) = split( /\t/, $_ );
        for ( $chapter, $word, $reading, $word_wordset ) {
            s/^\s+//;
            s/\s+$//;
        }

        if ( $word_wordset eq $wordset && !exists $words{$word} ) {

            # these words are not implemented, not portable
            next if $word eq ';CODE';
            next if $word eq 'ASSEMBLER';
            next if $word eq 'CODE';
            next if $word eq 'EDITOR';

            push( @pending, $word );
        }
    }

    note "$wordset not implemented: @pending";
}

unlink_testfiles();
done_testing();
