#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

print "Current directory:\n";
system("cd");
system("dir");

# no arguments
capture_nok( "blk2txt", "Usage: blk2txt <block-file> <text-file-base>\n" );

# single block
unlink <$test*>;
path("$test.dat")->spew_raw( "x" x 1024 );
run_ok("blk2txt $test.dat $test");
my @files = <$test-*.fth>;
is scalar(@files), 1;
is path("$test-0000.fth")->slurp_raw, ( "x" x 64 . "\n" ) x 16;

# alternated blocks
unlink <$test*>;
path("$test.dat")
    ->spew_raw( ( " " x 1024 )
    . ( "x" x 1024 )
        . ( " " x 1024 )
        . ( "y" x 1024 )
        . ( " " x 1024 )
        . ( "z" x 1024 ) );
run_ok("blk2txt $test.dat $test");
@files = <$test-*.fth>;
is scalar(@files), 6;
is path("$test-0000.fth")->slurp_raw, ("\n") x 16;
is path("$test-0001.fth")->slurp_raw, ( "x" x 64 . "\n" ) x 16;
is path("$test-0002.fth")->slurp_raw, ("\n") x 16;
is path("$test-0003.fth")->slurp_raw, ( "y" x 64 . "\n" ) x 16;
is path("$test-0004.fth")->slurp_raw, ("\n") x 16;
is path("$test-0005.fth")->slurp_raw, ( "z" x 64 . "\n" ) x 16;

# varying line lengths in text file
unlink <$test*>;
my $text  = "";
my $block = "";
for ( 1 .. 16 ) {
    my $len = $_ * 4;
    $text  .= "x" x $len . "\n";
    $block .= ( "x" x $len ) . ( " " x ( 64 - $len ) );
}
path("$test.dat")->spew_raw($block);
run_ok("blk2txt $test.dat $test");
@files = <$test-*.fth>;
is scalar(@files),                    1;
is path("$test-0000.fth")->slurp_raw, $text;

end_test;
