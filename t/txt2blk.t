#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

print "Current directory:\n";
system("cd");
system("dir");

# no arguments
capture_nok( "txt2blk", "Usage: txt2blk <text-file-base> <block-file>\n" );

# no input files
unlink <$test*>;
capture_nok( "txt2blk $test $test.dat",
    "\nError: No text files found for base test_t_txt2blk_t\n" );

# too many lines in text file
unlink <$test*>;
path("$test-0000.fth")->spew_raw( "\n" x 17 );
capture_nok( "txt2blk $test $test.dat",
    "\nError: Too many lines in text file $test-0000.fth\n" );

# line too long in text file
unlink <$test*>;
path("$test-0000.fth")->spew_raw( "x" x 65 );
capture_nok( "txt2blk $test $test.dat",
    "\nError: Line too long in text file $test-0000.fth line 1\n" );

# full block of 'x'
unlink <$test*>;
path("$test-0000.fth")->spew_raw( ( ( "x" x 64 ) . "\n" ) x 16 );
run_ok("txt2blk $test $test.dat");
is path("$test.dat")->slurp_raw, "x" x 1024;

# full block of 'x' with CR-LF
unlink <$test*>;
path("$test-0000.fth")->spew_raw( ( ( "x" x 64 ) . "\r\n" ) x 16 );
run_ok("txt2blk $test $test.dat");
is path("$test.dat")->slurp_raw, "x" x 1024;

# alternated blocks
unlink <$test*>;
path("$test-0001.fth")->spew_raw( ( ( "x" x 64 ) . "\n" ) x 16 );
path("$test-0003.fth")->spew_raw( ( ( "y" x 64 ) . "\n" ) x 16 );
path("$test-0005.fth")->spew_raw( ( ( "z" x 64 ) . "\n" ) x 16 );
run_ok("txt2blk $test $test.dat");
is path("$test.dat")->slurp_raw,
      ( " " x 1024 )
    . ( "x" x 1024 )
    . ( " " x 1024 )
    . ( "y" x 1024 )
    . ( " " x 1024 )
    . ( "z" x 1024 );

# varying line lengths in text file
unlink <$test*>;
my $text  = "";
my $block = "";
for ( 1 .. 16 ) {
    my $len = $_ * 4;
    $text  .= "x" x $len . "\n";
    $block .= ( "x" x $len ) . ( " " x ( 64 - $len ) );
}
path("$test-0000.fth")->spew_raw($text);
run_ok("txt2blk $test $test.dat");
is path("$test.dat")->slurp_raw, $block;

end_test;
