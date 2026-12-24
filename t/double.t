#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

note 'Test M*/';

# Basic arithmetic
forth_ok( "2. 6 3 M*/ .S",    "( 4 0 )" );
forth_ok( "5. -7 11 M*/ .S",  "( -3 -1 )" );
forth_ok( "5. 7 11 M*/ .S",   "( 3 0 )" );
forth_ok( "-5. 7 11 M*/ .S",  "( -3 -1 )" );
forth_ok( "-5. -7 11 M*/ .S", "( 3 0 )" );

# Exact division
forth_ok( "12. 5 3 M*/ .S",  "( 20 0 )" );
forth_ok( "-12. 5 3 M*/ .S", "( -20 -1 )" );
forth_ok( "12. -5 3 M*/ .S", "( -20 -1 )" );

# Truncation toward zero
forth_ok( "7. 1 2 M*/ .S",   "( 3 0 )" );
forth_ok( "-7. 1 2 M*/ .S",  "( -3 -1 )" );
forth_ok( "7. -1 2 M*/ .S",  "( -3 -1 )" );
forth_ok( "-7. -1 2 M*/ .S", "( 3 0 )" );

# Zero
forth_ok( "0. 123 7 M*/ .S", "( 0 0 )" );
forth_ok( "123. 0 7 M*/ .S", "( 0 0 )" );

# Large intermediate product (requires more than 64 bits)
forth_ok( "9223372036854775807. 2 2 M*/ .S",  "( -1 2147483647 )" );
forth_ok( "-9223372036854775808. 2 2 M*/ .S", "( 0 -2147483648 )" );

# INT32_MIN multiplication
forth_ok( "1. -2147483648 1 M*/ .S", "( -2147483648 -1 )" );

# Overflow
forth_nok( "9223372036854775807. 2 1 M*/", "\nError: Division overflow\n" );

# Division by zero
forth_nok( "2. 6 0 M*/", "\nError: Division by zero\n" );

note "Test DABS";
forth_ok( " 1. .S DABS .S", "( 1 0 )( 1 0 )" );
forth_ok( " 0. .S DABS .S", "( 0 0 )( 0 0 )" );
forth_ok( "-1. .S DABS .S", "( -1 -1 )( 1 0 )" );

end_test;
