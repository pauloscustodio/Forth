#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test QUIT";
note "Test REFILL";
forth_ok( "1 .S QUIT 2 .S", "( 1 )" );

note "Test EVALUATE";
forth_ok( "SOURCE-ID . '!' WORD SOURCE-ID .! COUNT EVALUATE .S", "3 -1 ( )" );

note "Test BYE";
forth_ok( "1 .S BYE 2 .S", "( 1 )" );

note "Test QUIT";
forth_ok( "1 .S QUIT 2 .S", "( 1 )" );

note "Test STATE";
forth_ok( "STATE @ .S",                         "( 0 )" );
forth_ok( ": x STATE @ ; IMMEDIATE : y x ; .S", "( 1 )" );

note "Test EXIT";
note "Test EXECUTE";
note "Test LITERAL";
note "Test [";
note "Test ]";
forth_ok( <<'END', "( 1 )" );
		: x [
		1 LITERAL
		] EXIT [
		2 LITERAL
		] ;
		' x EXECUTE
		.S
END

note "Test IMMEDIATE";
forth_ok( ": x 33 EMIT ; IMMEDIATE : y x ;", "!" );

end_test;
