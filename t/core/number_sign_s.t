#!/usr/bin/env perl

BEGIN { use lib 't'; require 'testlib.pl'; }

use Modern::Perl;

note "Test <#";
note "Test #S";
note "Test SIGN";
note "Test #>";
my $dir  = path($0)->dirname;
my $self = path($0)->basename(".t");
capture_ok( "forth $dir/input/$self.fth", "$dir/expected/$self.txt" );

unlink_testfiles();
done_testing();
