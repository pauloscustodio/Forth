#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test BL";
forth_ok( "BL .S", "( 32 )" );

note "Test PAD";
forth_ok( "PAD .S", "( 0 )" );

note "Test FALSE";
forth_ok( "FALSE .S", "( 0 )" );

note "Test TRUE";
forth_ok( "TRUE .S", "( -1 )" );

note "Test BASE";
note "Test DECIMAL";
note "Test HEX";
forth_ok( "        BASE @  DECIMAL .S", "( 10 )" );
forth_ok( "DECIMAL BASE @  DECIMAL .S", "( 10 )" );
forth_ok( "HEX     BASE @  DECIMAL .S", "( 16 )" );
forth_ok( "  2 BASE ! 1010 DECIMAL .S", "( 10 )" );
forth_ok( " 16 BASE !    A DECIMAL .S", "( 10 )" );
forth_ok( "HEX           A DECIMAL .S", "( 10 )" );
forth_ok( "DECIMAL 12345 .",            "12345" );
forth_ok( "DECIMAL 12345 HEX .",        "3039" );
forth_ok( "DECIMAL 12345 8 BASE ! .",   "30071" );
forth_ok( "DECIMAL 12345 2 BASE ! .",   "11000000111001" );
forth_ok( "DECIMAL 12345 36 BASE ! .",  "9IX" );

end_test;
