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

end_test;
