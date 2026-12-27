#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note 'Test !';
note 'Test @';
forth_ok( '10 PAD !  PAD @ .S  11 PAD ! PAD @ .S', "( 10 )( 10 11 )" );

note 'Test +!';
forth_ok( '10 PAD !  2 PAD +!  PAD @ .S', "( 12 )" );

note 'Test C!';
note 'Test C@';
forth_ok( '10 PAD C!  PAD C@ .S  11 PAD C! PAD C@ .S', "( 10 )( 10 11 )" );

note 'Test 2!';
note 'Test 2@';
forth_ok( '1234567890123. PAD 2!  PAD 2@ .S', "( 1912276171 287 )" );
forth_ok( '-1234567890123. PAD CELL+ 2! PAD CELL+ 2@ .S',
    "( -1912276171 -288 )" );

note "Test FILL";
forth_ok( "PAD 10 BL FILL PAD  5 'x' FILL PAD 10 TYPE", "xxxxx     " );
forth_ok( "PAD 10 BL FILL PAD  0 'x' FILL PAD 10 TYPE", "          " );
forth_ok( "PAD 10 BL FILL PAD -1 'x' FILL PAD 10 TYPE", "          " );

my $dump_pad = "";
for ( 0 .. 9 ) {
    $dump_pad .= "PAD $_ + C\@ . ";
}

note "Test ERASE";
forth_ok( <<END, "0 0 0 0 0 32 32 32 32 32 " );
		PAD 10 BL FILL 
		PAD 5 ERASE 
		$dump_pad
END

forth_ok( <<END, "32 32 32 32 32 32 32 32 32 32 " );
		PAD 10 BL FILL 
		PAD 0 ERASE 
		$dump_pad
END

forth_ok( <<END, "32 32 32 32 32 32 32 32 32 32 " );
		PAD 10 BL FILL 
		PAD -1 ERASE 
		$dump_pad
END

note "Test MOVE";
forth_ok( "BL WORD hello COUNT PAD SWAP MOVE PAD 5 TYPE", "hello" );

end_test;
