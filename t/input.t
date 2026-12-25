#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test SOURCE";
forth_ok( "SOURCE TYPE", "SOURCE TYPE" );

note "Test #IN";
forth_ok( "#IN @ .S", "( 8 )" );

note "Test >IN";
forth_ok( ">IN @ .S",           "( 6 )" );
forth_ok( "1 2 3 100 >IN ! .S", "" );

note "Test SOURCE-ID";
capture_ok( "echo SOURCE-ID .S | forth", "( 0 )" );
capture_ok( "forth -e 'SOURCE-ID .S'",   "( -1 )" );
forth_ok( "SOURCE-ID .S", "( 3 )" ); # 0=stdin, 1=stdout, 2=stderr, 3=first file

note "Test REFILL";
capture_ok( "forth -e 'REFILL .S'", "( 0 )" );
forth_ok( "REFILL .S", "" );
forth_ok( <<'END',     "( 1 2 3 )" );
    1 2 3
    .S
END

note "Test ACCEPT";
capture_ok( 'echo hello | forth -e "PAD 255 ACCEPT PAD SWAP TYPE"', "hello" );

note "Test ##SAVE-INPUT";
note "Test ##RESTORE-INPUT";
##forth_ok( ': x SAVE-INPUT S" .S" EVALUATE RESTORE-INPUT ; x .S', "( )( 0 )" );
##forth_ok( 'RESTORE-INPUT .S',                                    "( -1 )" );

end_test;
