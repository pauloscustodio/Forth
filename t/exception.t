#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test ABORT";
forth_nok( "ABORT", "" );

end_test;
