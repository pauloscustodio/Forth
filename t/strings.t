#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note 'Test S"';
forth_ok( '     S" "        TYPE',                    "" );
forth_ok( ' : x S" "    ; x TYPE',                    "" );
forth_ok( '     S" 123"     TYPE',                    "123" );
forth_ok( ' : x S" 123" ; x TYPE',                    "123" );
forth_ok( ' : x S" ' . ( 'x' x 1000 ) . '" ; x TYPE', 'x' x 1000 );
forth_ok( ' S" one" S" two" S" three" S" four" TYPE TYPE TYPE TYPE .S',
    "fourthreetwoone( )" );

end_test;
