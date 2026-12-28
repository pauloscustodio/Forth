#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test EVALUATE";
forth_ok( "SOURCE-ID . '!' WORD SOURCE-ID .! COUNT EVALUATE .S", "3 -1 ( )" );

note "Test '";
note "Test EXECUTE";
forth_nok( "'",       "\nError: No word found\n" );
forth_nok( "' hello", "\nError: Undefined word: hello\n" );
forth_ok( "1 2 3 ' .S EXECUTE", "( 1 2 3 )" );

diag "SKIP until ['] defined";
if (0) {
    note "Test [']";
    note "Test EXECUTE";
    forth_nok( ": x ['] hello ; x", "\nError: Undefined word: hello\n" );
    forth_ok( ": x ['] .S EXECUTE ; 1 2 3 x", "( 1 2 3 )" );
}

diag "SKIP until [ ] defined";
if (0) {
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
}

end_test;
