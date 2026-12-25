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

note "Test PARSE";
forth_ok( <<'END', "( )" );
		'!' PARSE
		TYPE .S
END
forth_ok( "'!' PARSE ! TYPE .S",                                 "( )" );
forth_ok( "'!' PARSE abc! TYPE '!' EMIT '!' PARSE def! TYPE .S", "abc!def( )" );

note "Test PARSE-NAME";
forth_ok( <<END, "( )" );
		PARSE-NAME
		TYPE .S
END
forth_ok( "PARSE-NAME  !   TYPE .S", "!( )" );
forth_ok( "PARSE-NAME  abc TYPE '!' EMIT PARSE-NAME def TYPE .S",
    "abc!def( )" );

note "Test CHAR";
forth_ok( "CHAR ! .S", "( 33 )" );

#note "Test ##[CHAR]";
#forth_ok( ": x [CHAR] ! ; x .S", "( 33 )" );

note "Test >NUMBER";
note "Test BASE";
note "Test DECIMAL";
note "Test HEX";

forth_ok( ( "0" x 255 ) . " .S", "( 0 )" );

# not a number
forth_ok( "0. 1000 0            >NUMBER      .S", "( 0 0 1000 0 )" );
forth_ok( "0. BL WORD abc COUNT >NUMBER TYPE .S", "abc( 0 0 )" );

# wrong digit base 2
forth_ok( "0. BL WORD 102 COUNT 2 BASE ! >NUMBER DECIMAL TYPE .S", "2( 2 0 )" );

# wrong digit base 10
forth_ok( "0. BL WORD 10a COUNT >NUMBER TYPE .S", "a( 10 0 )" );

# wrong digit base 16
forth_ok( "0. BL WORD 10g COUNT HEX >NUMBER DECIMAL TYPE .S", "g( 16 0 )" );

# base = 2
forth_ok( "0. BL WORD 11111111 COUNT 2 BASE ! >NUMBER DECIMAL TYPE .S",
    "( 255 0 )" );

# base = 8
forth_ok( "0. BL WORD 7777 COUNT 8 BASE ! >NUMBER DECIMAL TYPE .S",
    "( 4095 0 )" );

# base = 16
forth_ok( "0. BL WORD FFF COUNT 16 BASE ! >NUMBER DECIMAL TYPE .S",
    "( 4095 0 )" );
forth_ok( "0. BL WORD FFF COUNT HEX >NUMBER DECIMAL TYPE .S", "( 4095 0 )" );

# base = 36
forth_ok( "0. BL WORD z COUNT 36 BASE ! >NUMBER DECIMAL TYPE .S", "( 35 0 )" );
forth_ok( "0. BL WORD 100 COUNT 36 BASE ! >NUMBER DECIMAL TYPE .S",
    "( 1296 0 )" );

end_test;
