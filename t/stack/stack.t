#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

use Modern::Perl;

# double-cell stack operations tests
run_ok(
"gcc -std=c11 -Wall -Wextra -Werror -I. t/stack/stack.c stack.c -o ${test}.exe"
);
run_ok("./${test}.exe");

unlink_testfiles();
done_testing();
