#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note 'Test ."';
forth_ok( '     ." "    ',                       "" );
forth_ok( ' : x ." " ; x',                       "" );
forth_ok( '     ." 123"    ',                    "123" );
forth_ok( ' : x ." 123" ; x',                    "123" );
forth_ok( ' : x ." ' . ( 'x' x 1000 ) . '" ; x', 'x' x 1000 );

note 'Test S"';
forth_ok( '     S" "        TYPE',                    "" );
forth_ok( ' : x S" "    ; x TYPE',                    "" );
forth_ok( '     S" 123"     TYPE',                    "123" );
forth_ok( ' : x S" 123" ; x TYPE',                    "123" );
forth_ok( ' : x S" ' . ( 'x' x 1000 ) . '" ; x TYPE', 'x' x 1000 );
forth_ok( ' S" one" S" two" S" three" S" four" TYPE TYPE TYPE TYPE .S',
    "fourthreetwoone( )" );
forth_ok( "S\" first\"\nS\" second\"\nTYPE TYPE",         "secondfirst" );
forth_ok( "S\" first\"\n32 WORD ignored DROP\nTYPE",      "first" );
forth_ok( "S\" first\"\nS\\\" second\"\nTYPE TYPE",       "secondfirst" );
forth_ok( "S\" first\"\nS\" 1 2 + DROP\" EVALUATE\nTYPE", "first" );
forth_ok( ' S" ' . ( 'x' x 1000 ) . '" TYPE',             'x' x 1000 );

note 'Test S\\"';
forth_ok( <<'END', <<'END' );
S\" hello \a \b \e \f \l \m \n \q \r \t \v \z \" \xff \\" DUMP
END

00000220                             68 65 6c 6c 6f 20 07           hello .
00000230  20 08 20 1b 20 0c 20 0a 20 0d 0a 20 0a 20 22 20   . . . . .. . " 
00000240  0d 20 09 20 0b 20 00 20 22 20 ff 20 5c           . . . . " . \   
END

forth_ok( <<'END', <<'END' );
: x S\" hello \a \b \e \f \l \m \n \q \r \t \v \z \" \xff \\" ; 
x 2DUP PAD SWAP MOVE
SWAP DROP PAD SWAP DUMP
END

00000000  68 65 6c 6c 6f 20 07 20 08 20 1b 20 0c 20 0a 20  hello . . . . . 
00000010  0d 0a 20 0a 20 22 20 0d 20 09 20 0b 20 00 20 22  .. . " . . . . "
00000020  20 ff 20 5c                                       . \            
END

end_test;
