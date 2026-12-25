#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test TYPE";
note "Test SOURCE";
forth_ok( "SOURCE TYPE", "SOURCE TYPE" );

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
note "Test TYPE";
note "Test SIGN";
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

note "Test ?";
forth_ok( "0 ? .",          "0 0 " );
forth_ok( "-12345 ? .",     "-12345 -12345 " );
forth_ok( "12345 ? .",      "12345 12345 " );
forth_ok( "255 HEX ? .",    "FF FF " );
forth_ok( "1 ? 2 ? 3 ? .S", "1 2 3 ( 1 2 3 )" );

note 'Test D.';
forth_ok( "1. D. .S",  "1 ( )" );
forth_ok( "-1. D. .S", "-1 ( )" );

note 'Test D.R';
forth_ok( "1. 0 D.R", "1" );
forth_ok( "1. 1 D.R", "1" );
forth_ok( "1. 2 D.R", " 1" );
forth_ok( "1. 3 D.R", "  1" );
forth_ok( "1. 4 D.R", "   1" );

forth_ok( "-1. 0 D.R", "-1" );
forth_ok( "-1. 1 D.R", "-1" );
forth_ok( "-1. 2 D.R", "-1" );
forth_ok( "-1. 3 D.R", " -1" );
forth_ok( "-1. 4 D.R", "  -1" );

note "Test U.";
forth_ok( "    0 U.", "0 " );
forth_ok( "   -1 U.", "4294967295 " );
forth_ok( "12345 U.", "12345 " );

note "Test .R";
forth_ok( "-123 0 .R", "-123" );
forth_ok( "-123 1 .R", "-123" );
forth_ok( "-123 2 .R", "-123" );
forth_ok( "-123 3 .R", "-123" );
forth_ok( "-123 4 .R", "-123" );
forth_ok( "-123 5 .R", " -123" );
forth_ok( "123 0 .R",  "123" );
forth_ok( "123 1 .R",  "123" );
forth_ok( "123 2 .R",  "123" );
forth_ok( "123 3 .R",  "123" );
forth_ok( "123 4 .R",  " 123" );
forth_ok( "123 5 .R",  "  123" );

note "Test U.R";
forth_ok( "123 0 U.R", "123" );
forth_ok( "123 1 U.R", "123" );
forth_ok( "123 2 U.R", "123" );
forth_ok( "123 3 U.R", "123" );
forth_ok( "123 4 U.R", " 123" );
forth_ok( "123 5 U.R", "  123" );

forth_ok( "-1 7 U.R",  "4294967295" );
forth_ok( "-1 8 U.R",  "4294967295" );
forth_ok( "-1 9 U.R",  "4294967295" );
forth_ok( "-1 10 U.R", "4294967295" );
forth_ok( "-1 11 U.R", " 4294967295" );
forth_ok( "-1 12 U.R", "  4294967295" );

end_test;
