#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

use Modern::Perl;

note "Test COUNT";
note "Test WORD";
note "Test TYPE";
my $dir  = path($0)->dirname;
my $self = path($0)->basename(".t");
capture_ok( "forth $dir/input/$self.fth", "$dir/expected/$self.txt" );

unlink_testfiles();
done_testing();
