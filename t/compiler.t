#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test QUIT";
note "Test REFILL";
note "Test INTERPRET";
forth_ok( "1 .S QUIT 2 .S", "( 1 )" );

note "Test EVALUATE";
forth_ok( "SOURCE-ID . '!' WORD SOURCE-ID .! COUNT EVALUATE .S", "3 -1 ( )" );

note "Test BYE";
forth_ok( "1 .S BYE 2 .S", "( 1 )" );

note "Test QUIT";
forth_ok( "1 .S QUIT 2 .S", "( 1 )" );

end_test;
