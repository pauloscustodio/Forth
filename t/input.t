#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test SOURCE";
forth_ok( "SOURCE TYPE", "SOURCE TYPE" );

note "Test TIB";
forth_ok( "TIB 11 TYPE", "TIB 11 TYPE" );
forth_ok( "TIB .S",      "( 4616 )" );

note "Test #IN";
forth_ok( "#IN @ .S", "( 8 )" );

note "Test #TIB";
forth_ok( "#TIB @ .S", "( 9 )" );

note "Test >IN";
forth_ok( ">IN @ .S",           "( 6 )" );
forth_ok( "1 2 3 100 >IN ! .S", "" );

note "Test SOURCE-ID";
capture_ok( "echo SOURCE-ID .S | forth", "( 0 )" );
capture_ok( 'forth -e "SOURCE-ID .S"',   "( -1 )" );
forth_ok( "SOURCE-ID .S", "( 3 )" ); # 0=stdin, 1=stdout, 2=stderr, 3=first file

note "Test REFILL";
capture_ok( 'forth -e "REFILL .S"', "( 0 )" );
forth_ok( "REFILL .S", "" );
forth_ok( <<'END',     "( 1 2 3 )" );
    1 2 3
    .S
END

# from John Hayes test suite
forth_ok( <<'END', "( -1 -1 )" );
: GS1 S" SOURCE" 2DUP EVALUATE
       >R SWAP >R = R> R> = ;
GS1 .S
END

note "Test ACCEPT";
capture_ok( 'echo hello | forth -e "PAD 255 ACCEPT PAD SWAP TYPE"', "hello" );

note "Test EXPECT";
note "Test SPAN";
path("$test.txt")->spew_raw("hello\n");
capture_ok(
    'forth -e "PAD 255 EXPECT SPAN @ . .S PAD SPAN @ TYPE" <' . "$test.txt",
    "5 ( )hello" );

note "Test SOURCE-ID";
capture_ok( "echo SOURCE-ID .S | forth", "( 0 )" );
forth_ok( "SOURCE-ID .S",                             "( 3 )" );
forth_ok( "CHAR ! WORD SOURCE-ID! COUNT EVALUATE .S", "( -1 )" );

note "Test QUERY";
capture_ok( 'echo .S | forth -e "1 2 QUERY INTERPRET"', "( 1 2 )" );

note "Test SAVE-INPUT";
note "Test RESTORE-INPUT";
forth_ok( ': x SAVE-INPUT S" .S" EVALUATE RESTORE-INPUT ; x .S',
    '( 0 0 49 51 0 1 6 )( 0 )' );
forth_ok( ': x SAVE-INPUT S" 123" EVALUATE DROP RESTORE-INPUT ; x .S',
    '( 0 )' );
forth_ok( '0 RESTORE-INPUT .S',                               '( -1 )' );
forth_ok( ': x SAVE-INPUT S" RESTORE-INPUT" EVALUATE ; x .S', '( -1 )' );
forth_ok( <<'END',                                            '( 0 )( 0 42 )' );
: x SAVE-INPUT REFILL DROP RESTORE-INPUT ; x .S
42 .S
END

note "Test EVALUATE";
forth_ok( ': x S" 1" EVALUATE 2 ; x 3 .S', '( 1 2 3 )' );
forth_ok( ': x S" " EVALUATE 2 ; x 3 .S',  '( 2 3 )' );
forth_ok(
    ': inner S" 1" EVALUATE 2 ; : outer S" inner 3" EVALUATE 4 ; outer 5 .S',
    '( 1 2 3 4 5 )' );
forth_ok(
    ': x SAVE-INPUT S" 1" EVALUATE DROP RESTORE-INPUT ; S" x" EVALUATE .S',
    '( 0 )' );

# John Hayes test - fix #2
forth_ok( <<'END', "( 11111 0 22222 )" );
    VARIABLE (\?) 0 (\?) !
    : [?IF]  ( f -- )  (\?) ! ; IMMEDIATE
    : [?ELSE]  ( -- )  (\?) @ 0= (\?) ! ; IMMEDIATE
    : [?THEN]  ( -- )  0 (\?) ! ; IMMEDIATE
    : \?  ( "..." -- )  (\?) @ IF EXIT THEN SOURCE >IN ! DROP ; IMMEDIATE

    VARIABLE SIV -1 SIV !
    : NEVEREXECUTED ABORT" This should never be executed" ;

    11111 SAVE-INPUT

    SIV @

    [?IF]
    \?   0 SIV !
    \?   RESTORE-INPUT
    \?   NEVEREXECUTED
    \?   33333
    [?ELSE]
    \? 	 22222
    [?THEN]

    .S
END

end_test;
