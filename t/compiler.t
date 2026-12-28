#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test EVALUATE";
forth_ok( "SOURCE-ID . '!' WORD SOURCE-ID .! COUNT EVALUATE .S", "3 -1 ( )" );

note "Test '";
note "Test EXECUTE";
forth_nok( "'",       "\nError: No word found\n" );
forth_nok( "' hello", "\nError: Undefined word: hello\n" );
forth_ok( "1 2 3 ' .S EXECUTE", "( 1 2 3 )" );

note "Test [']";
note "Test EXECUTE";
forth_nok( ": x ['] hello ; x", "\nError: Undefined word: hello\n" );
forth_ok( ": x ['] .S EXECUTE ; 1 2 3 x", "( 1 2 3 )" );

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

note 'Test 2LITERAL';
forth_ok( ": xx [ 1. ] 2LITERAL ; .S xx .S",  "( )( 1 0 )" );
forth_ok( ": xx [ -1. ] 2LITERAL ; .S xx .S", "( )( -1 -1 )" );

note "Test FLITERAL";
forth_ok( ": x [ 1e FLITERAL ] [ 2e ] FLITERAL ; x .FS", "(F: 1 2 )" );

note "Test STATE";
forth_ok( "STATE @ .S",                         "( 0 )" );
forth_ok( ": x STATE @ ; IMMEDIATE : y x ; .S", "( 1 )" );

note "Test :";
note "Test ;";
forth_nok( ":", "\nError: Missing word name\n" );
forth_ok( ": " . ( "x" x 255 ) . " ;", "" );
forth_nok( ": x [ :", "\nError: Compiler nesting\n" );
forth_nok( ";",       "\nError: Compiler nesting\n" );
forth_ok( ": x DUP ; 1 x .S", "( 1 1 )" );

note "Test :NONAME";
forth_ok( ":NONAME 1 . ; EXECUTE .S", "1 ( )" );

# do not find entries with empty names
forth_ok( '               0 PAD C! PAD FIND NIP 0= .S', "( -1 )" );
forth_ok( ':NONAME ; DROP 0 PAD C! PAD FIND NIP 0= .S', "( -1 )" );

note "Test CREATE";
forth_nok( "CREATE", "\nError: Missing word name\n" );
forth_ok( "CREATE " . ( "x" x 255 ), "" );
forth_ok( "CREATE x 123 , x @ .S", "( 123 )" );

note "Test VARIABLE";
forth_ok( "VARIABLE x  123 x !  ' x >BODY @  .S", "( 123 )" );

note 'Test 2VARIABLE';
forth_ok( "2VARIABLE xx xx 2@ .S",           "( 0 0 )" );
forth_ok( "2VARIABLE xx 1. xx 2! xx 2@ .S",  "( 1 0 )" );
forth_ok( "2VARIABLE xx -1. xx 2! xx 2@ .S", "( -1 -1 )" );

note 'Test FVARIABLE';
forth_ok( "FVARIABLE xx xx F@ .FS",           "(F: 0 )" );
forth_ok( "FVARIABLE xx 1e xx F! xx F@ .FS",  "(F: 1 )" );
forth_ok( "FVARIABLE xx -1e xx F! xx F@ .FS", "(F: -1 )" );

note "Test BUFFER:";
forth_ok( "127 BUFFER: buf1  127 BUFFER: buf2  buf1 buf2 - ABS 127 > .S",
    "( -1 )" );

note "Test CONSTANT";
forth_ok( "123 CONSTANT x  x  .S", "( 123 )" );

note "Test 2CONSTANT";
forth_ok( "1. .S 2CONSTANT xx .S xx .S",  "( 1 0 )( )( 1 0 )" );
forth_ok( "-1. .S 2CONSTANT xx .S xx .S", "( -1 -1 )( )( -1 -1 )" );

note 'Test FCONSTANT';
forth_ok( "1e .FS FCONSTANT xx .FS xx .FS",  "(F: 1 ) (F: ) (F: 1 )" );
forth_ok( "-1e .FS FCONSTANT xx .FS xx .FS", "(F: -1 ) (F: ) (F: -1 )" );

note "Test VALUE";
note "Test TO";
forth_ok( "10 VALUE ten .S ten .S",                    "( )( 10 )" );
forth_ok( "10 VALUE ten      20 TO ten     .S ten .S", "( )( 20 )" );
forth_ok( "10 VALUE ten  : x 20 TO ten ; x .S ten .S", "( )( 20 )" );
forth_nok( "10 CONSTANT ten 20 TO ten",
    "\nError: TO requires a VALUE, 2VALUE or FVALUE\n" );
forth_nok(
    "10 CONSTANT ten : x 20 TO ten ;",
    "\nError: TO requires a VALUE, 2VALUE or FVALUE\n"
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
    "\nError: TO requires a VALUE, 2VALUE or FVALUE\n" );
forth_nok( "1. 2CONSTANT xx : x 2. TO xx ;",
    "\nError: TO requires a VALUE, 2VALUE or FVALUE\n" );
forth_nok( "TO",           "\nError: Missing word name\n" );
forth_nok( "1 TO missing", "\nError: Undefined word: missing\n" );

note "Test FVALUE";
note "Test TO";
forth_ok( "1.23e FVALUE num .FS num .FS", "(F: )(F: 1.23 )" );
forth_ok( "1.23e FVALUE num      2.34e TO num     .FS num .FS",
    "(F: )(F: 2.34 )" );
forth_ok( "1.23e FVALUE num  : x 2.34e TO num ; x .FS num .FS",
    "(F: )(F: 2.34 )" );

note "Test DOES>";
forth_ok( ": x CREATE , DOES> @ 2* ;  2 x a  a .S", "( 4 )" );

note "Test POSTPONE";
forth_ok( <<'END', <<'END' );
	: x 123 ;						.S CR
	: y POSTPONE x ; IMMEDIATE		.S CR
	: z y ;							.S CR
	z . 							.S CR
END
( ) 
( ) 
( ) 
123 ( ) 
END

forth_ok( <<'END', "0 ( )" );
	: skip POSTPONE \ ;
	skip : x 123 ;
	BL WORD x FIND NIP . \ 0
	.S
END

note "Test COMPILE,";

# from John Hayes
forth_ok( <<'END', "( 246 )" );
:NONAME DUP + ; CONSTANT DUP+
: Q DUP+ COMPILE, ; 
: AS1 [ Q ] ;
123 AS1 .S
END

note "Test [COMPILE]";
diag "Skip, needs THEN";
if (0) {
    my $func = <<END;
	: ENDIF [COMPILE] THEN ; IMMEDIATE  
	: x IF 1 . ELSE 2 . ENDIF ;
END
    forth_ok( "$func  0 x", "2 " );
    forth_ok( "$func -1 x", "1 " );
}

note "Test DEFER";
note "Test DEFER@";
note "Test DEFER!";
forth_nok( "DEFER hello hello .S", "" );
forth_ok( "DEFER hello ' * ' hello DEFER!  2 3 hello .S", "( 6 )" );
forth_ok( "DEFER hello ' + ' hello DEFER!  2 3 hello .S", "( 5 )" );
forth_ok( "DEFER hello ' + ' hello DEFER!  ' hello DEFER@  ' + =  .S",
    "( -1 )" );

note "Test ACTION-OF";
my $action1 =
"DEFER hello  : action-of-hello ACTION-OF hello ;  ' * ' hello DEFER!  2 3 hello .S";
my $action2 = "ACTION-OF hello  ' * = .S";
my $action3 = "action-of-hello  ' * = .S";
forth_ok( "$action1",                   "( 6 )" );
forth_ok( "$action1 $action2",          "( 6 )( 6 -1 )" );
forth_ok( "$action1 $action2 $action3", "( 6 )( 6 -1 )( 6 -1 -1 )" );

note "Test IS";
forth_ok(
"DEFER hello : is-hello IS hello ; ' * IS hello 2 3 hello . ' + is-hello 2 3 hello . .S",
    "6 5 ( )"
);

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

note "Test IMMEDIATE";
forth_ok( ": x 33 EMIT ; IMMEDIATE : y x ;", "!" );

end_test;
