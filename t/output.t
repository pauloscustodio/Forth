#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test BASE";
note "Test DECIMAL";
note "Test HEX";
forth_ok( "        BASE @  DECIMAL .S", "( 10 )" );
forth_ok( "DECIMAL BASE @  DECIMAL .S", "( 10 )" );
forth_ok( "HEX     BASE @  DECIMAL .S", "( 16 )" );
forth_ok( "  2 BASE ! 1010 DECIMAL .S", "( 10 )" );
forth_ok( " 16 BASE !    A DECIMAL .S", "( 10 )" );
forth_ok( "HEX           A DECIMAL .S", "( 10 )" );
forth_ok( "DECIMAL 12345 HEX .",        "3039" );
forth_ok( "DECIMAL 12345 8 BASE ! .",   "30071" );
forth_ok( "DECIMAL 12345 2 BASE ! .",   "11000000111001" );
forth_ok( "DECIMAL 12345 36 BASE ! .",  "9IX" );

note "Test EMIT";
forth_ok( "33 EMIT", "!" );

note "Test CR";
forth_ok( "CR", "\n" );

note "Test SPACE";
forth_ok( "SPACE", " " );

note "Test SPACES";
forth_ok( "-1 SPACES", "" );
forth_ok( " 0 SPACES", "" );
forth_ok( " 1 SPACES", " " );
forth_ok( " 2 SPACES", "  " );
forth_ok( " 3 SPACES", "   " );

note "Test <#";
note "Test #";
note "Test #S";
note "Test #>";
forth_ok( " 1234567890123. .S SWAP OVER DABS <# #S ROT SIGN #> TYPE",
    "( 1912276171 287 )1234567890123" );
forth_ok( " -1 -1 HEX <# #S #> TYPE .S", "FFFFFFFFFFFFFFFF( )" );
forth_ok( "255. HEX <# #S #> TYPE",      "FF" );
forth_ok( <<'END', "( 1912276171 287 )1,234,567,890,123" );
		   1234567890123. .S 
		   <# 
		   # # # ',' HOLD 
		   # # # ',' HOLD 
		   # # # ',' HOLD 
		   # # # ',' HOLD 
		   #S #> TYPE
END
forth_ok( "-1234567890123. SWAP OVER DABS .S <# #S ROT SIGN #> TYPE",
    "( -288 1912276171 287 )-1234567890123" );
forth_ok( "0. <# " . ( "#\n" x 254 ) . " #> TYPE", "0" x 254 );
forth_nok(
    "0. <# " . ( "#\n" x 255 ) . " #> TYPE",
    "\nError: Number buffer overflow\n"
);

note "Test SIGN";
forth_ok( "<#  127. TUCK DABS #S ROT SIGN #> TYPE .S", '127( )' );
forth_ok( "<# -127. TUCK DABS #S ROT SIGN #> TYPE .S", '-127( )' );

note "Test HOLD";
forth_ok( "<# 12700 0 # # ',' HOLD #S '\$' HOLD #> TYPE .S", '$127,00( )' );

note "Test HOLDS";
forth_ok( "127. <# #S BL WORD Number: COUNT HOLDS #> TYPE .S",
    "Number:127( )" );

note "Test .";
forth_ok( "0 .",       "0 " );
forth_ok( "-12345 .",  "-12345 " );
forth_ok( "12345 .",   "12345 " );
forth_ok( "255 HEX .", "FF " );

end_test;
