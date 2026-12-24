#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test WORD";
note "Test COUNT";
note "Test TYPE";
forth_ok( "BL WORD hello COUNT TYPE", "hello" );
forth_ok( <<'END',                    "hello" );
		'.' WORD hello
		COUNT TYPE
END
forth_ok( <<'END', "( 16783 0 )" );
        BL WORD 
        COUNT .S
END

end_test;
