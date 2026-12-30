#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note "Test TRACE";
forth_ok( "-1 TRACE ! : x DUP + 2 * ; 1 x .", <<END );
":" 
>> : ( ) "DUP" "+" "2" "*" ";" 
>> ; ( ) "1" "x" 
>> x ( 1 ) 
>> DUP ( 1 1 ) 
>> + ( 2 ) 
>> (LITERAL) ( 2 2 ) 
>> * ( 4 ) 
>> EXIT ( 4 ) "." 
>> . 4 ( ) 
END

path("$test.fs")->spew_raw(": x DUP + 2 * ; 1 x .");
capture_ok( "forth -t $test.fs", <<'END' );
":" 
>> : ( ) "DUP" "+" "2" "*" ";" 
>> ; ( ) "1" "x" 
>> x ( 1 ) 
>> DUP ( 1 1 ) 
>> + ( 2 ) 
>> (LITERAL) ( 2 2 ) 
>> * ( 4 ) 
>> EXIT ( 4 ) "." 
>> . 4 ( ) 
END

end_test;
