#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test ABS";
forth_ok( " 1 .S ABS .S", "( 1 )( 1 )" );
forth_ok( " 0 .S ABS .S", "( 0 )( 0 )" );
forth_ok( "-1 .S ABS .S", "( -1 )( 1 )" );

note "Test S>D";
forth_ok( " 5 S>D .S", "( 5 0 )" );
forth_ok( " 0 S>D .S", "( 0 0 )" );
forth_ok( "-5 S>D .S", "( -5 -1 )" );

end_test;
