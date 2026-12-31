#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note 'Test ,';
note 'Test HERE';
forth_ok( 'HERE 123 , @ .S',           "( 123 )" );
forth_ok( "HERE 123 , HERE SWAP - .S", "( 4 )" );

note 'Test C,';
note 'Test HERE';
note 'Test COUNT';
note 'Test TYPE';
forth_ok( "HERE 2 C, 'O' C, 'K' C, COUNT TYPE", "OK" );

note "Test FIND";
note "Test COUNT";
note "Test TYPE";
forth_ok( "BL WORD hello   FIND NIP .S",                   "( 0 )" );
forth_ok( "BL WORD hello   FIND DROP COUNT TYPE",          "hello" );
forth_ok( "BL WORD dup     FIND SWAP ' dup     = SWAP .S", "( -1 -1 )" );
forth_ok( "BL WORD literal FIND SWAP ' literal = SWAP .S", "( -1 1 )" );
forth_ok( "BL WORD DuP FIND SWAP ' DUP = SWAP .S",         "( -1 -1 )" );
forth_ok( ": item 1 ; : item 2 ; BL WORD item FIND SWAP ' item = SWAP .S",
    "( -1 -1 )" );
forth_ok( ": item 1 ; IMMEDIATE BL WORD item FIND SWAP ' item = SWAP .S",
    "( -1 1 )" );

note "Test >BODY";
forth_ok( "CREATE x 123 , ' x >BODY @ .S", "( 123 )" );

note "Test ALIGN";
forth_ok( "HERE ALIGN HERE SWAP - .S",      "( 0 )" );
forth_ok( "1 C, HERE ALIGN HERE SWAP - .S", "( 3 )" );

note "Test ALIGNED";
forth_ok( "0 ALIGNED .S", "( 0 )" );
forth_ok( "1 ALIGNED .S", "( 4 )" );
forth_ok( "2 ALIGNED .S", "( 4 )" );
forth_ok( "3 ALIGNED .S", "( 4 )" );
forth_ok( "4 ALIGNED .S", "( 4 )" );
forth_ok( "5 ALIGNED .S", "( 8 )" );

note "Test ALLOT";
forth_ok( "HERE  1 ALLOT HERE SWAP - .S", "( 1 )" );
forth_ok( "HERE -1 ALLOT HERE SWAP - .S", "( -1 )" );

note "Test UNUSED";
forth_ok( "UNUSED 1 , UNUSED - .S", "( 4 )" );

note "Test LATEST";
forth_ok( "CREATE x 123 , LATEST >BODY @ .S", "( 123 )" );

note "Test MARKER";
forth_ok( <<END, "( -1 -1 )" );
		HERE
		MARKER mark
		CREATE x 1 , 2 , 3 , 4 , 5 , 6 , 7 , 8 , 9 , 10 ,
		CREATE y 1 , 2 , 3 , 4 , 5 , 6 , 7 , 8 , 9 , 10 ,
		CREATE z 1 , 2 , 3 , 4 , 5 , 6 , 7 , 8 , 9 , 10 ,
		DUP HERE <> SWAP
		mark
		HERE =
		.S
END

note "Test BEGIN-STRUCTURE";
note "Test +FIELD";
note "Test END-STRUCTURE";
forth_ok( <<'END', "( ) ( 8 1000 1004 ) " );
	BEGIN-STRUCTURE point
		1 CELLS +FIELD p.x
		1 CELLS +FIELD p.y
	END-STRUCTURE
	.S
	point 
	1000 p.x
	1000 p.y
	.S
END

note "Test CFIELD:";
note "Test FIELD:";
note "Test 2FIELD:";
note "Test FFIELD:";
note "Test SFFIELD:";
note "Test DFFIELD:";
forth_ok( <<'END', "( ) ( 44 1000 1004 1008 1012 1020 1028 1036 ) " );
	BEGIN-STRUCTURE s
		CFIELD:  s.char1
		FIELD:   s.cell
		CFIELD:  s.char2
		2FIELD:  s.dcell
		FFIELD:  s.fcell
		SFFIELD: s.sfcell
		DFFIELD: s.dfcell
	END-STRUCTURE
	.S
	s 
	1000 s.char1
	1000 s.cell
	1000 s.char2
	1000 s.dcell
	1000 s.fcell
	1000 s.sfcell
	1000 s.dfcell
	.S
END

end_test;
