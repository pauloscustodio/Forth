#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note 'Test COUNT';
note 'Test TYPE';
forth_ok( "HERE 2 C, 'O' C, 'k' C,  COUNT TYPE", "Ok" );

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

note 'Test S"';
forth_ok( '     S" "        TYPE',                    "" );
forth_ok( ' : x S" "    ; x TYPE',                    "" );
forth_ok( '     S" 123"     TYPE',                    "123" );
forth_ok( ' : x S" 123" ; x TYPE',                    "123" );
forth_ok( ' : x S" ' . ( 'x' x 1000 ) . '" ; x TYPE', 'x' x 1000 );
forth_ok( ' S" one" S" two" S" three" S" four" TYPE TYPE TYPE TYPE .S',
    "fourthreetwoone( )" );

end_test;
