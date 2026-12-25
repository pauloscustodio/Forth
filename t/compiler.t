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

note "Test VALUE";
note "Test TO";
forth_ok( "10 VALUE ten .S ten .S",                    "( )( 10 )" );
forth_ok( "10 VALUE ten      20 TO ten     .S ten .S", "( )( 20 )" );
forth_ok( "10 VALUE ten  : x 20 TO ten ; x .S ten .S", "( )( 20 )" );
forth_nok( "10 CONSTANT ten 20 TO ten",
    "\nError: TO requires a VALUE or 2VALUE\n" );
forth_nok(
    "10 CONSTANT ten : x 20 TO ten ;",
    "\nError: TO requires a VALUE or 2VALUE\n"
);

note "Test 2VALUE";
note "Test TO";
forth_ok( "HEX 123456712345678. 2VALUE xx .S xx .S",
    "( )( 305419896 19088743 )" );
forth_ok( "HEX 123456712345678. 2VALUE xx 1111111122222222. TO xx .S xx .S",
    "( )( 572662306 286331153 )" );
forth_ok(
    "HEX 123456712345678. 2VALUE xx : x 1111111122222222. TO xx ; x .S xx .S",
    "( )( 572662306 286331153 )" );
forth_ok( "-1. 2VALUE xx : set TO xx ; 123 0. set xx .S -1. TO xx xx .S",
    "( 123 0 0 )( 123 0 0 -1 -1 )" );
forth_nok( "1. 2CONSTANT xx 2. TO xx",
    "\nError: TO requires a VALUE or 2VALUE\n" );
forth_nok( "1. 2CONSTANT xx : x 2. TO xx ;",
    "\nError: TO requires a VALUE or 2VALUE\n" );
forth_nok( "TO",           "\nError: Missing word name\n" );
forth_nok( "1 TO missing", "\nError: Undefined word: missing\n" );

note "Test DOES>";
forth_ok( ": x CREATE , DOES> @ 2* ;  2 x a  a .S", "( 4 )" );

note "Test (";
forth_ok( "1 ( 2 3)4 .S", "( 1 4 )" );
forth_ok( <<'END',        "( 1 7 )" );
		1 ( 2 3
		4   5 6 ) 7
		.S
END

diag "Skip, needs INCLUDED support";
if (0) {
    path("$test.inc")->spew(<<'END');
21 (
22
23
END
    forth_ok( <<END, "( 1 21 )" );
		1 S" $test.inc" INCLUDED
		.S
END
}

forth_ok( ": x 1 ( 2 3)4 ; x .S", "( 1 4 )" );

note "Test \\";
forth_ok( <<'END', "( 1 4 )" );
		1 \ 2 3
		4 \ 5 6
		.S
END

forth_ok( <<'END', "( 1 4 )" );
		: x
		  1 \ 2 3
		  4 \ 5 6 
		;
		x .S
END

note "Test #!";
forth_ok( <<'END', "( 1 4 )" );
		1 #! 2 3
		4 #! 5 6
		.S
END

forth_ok( <<'END', "( 1 4 )" );
		: x
		  1 #! 2 3
		  4 #! 5 6 
		;
		x .S
END

end_test;
