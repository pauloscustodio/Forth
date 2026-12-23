#!/usr/bin/env perl

#------------------------------------------------------------------------------
# C implementation of a Forth interpreter
# Copyright (c) Paulo Custodio, 2020-2026
# License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
#------------------------------------------------------------------------------

use Modern::Perl;
use Test::More;
use Test::HexDifferences;
use Config;
use Capture::Tiny 'capture_merged';
use Path::Tiny;
use Text::Diff;
use File::Spec;
use Text::ParseWords qw(shellwords);

$ENV{PATH} = join( $Config{path_sep}, "." );

use vars '$test', '$null';
$test = "test_" . ( $0 =~ s/\W/_/gr );
$null = ( $^O eq 'MSWin32' ) ? 'nul' : '/dev/null';

unlink_testfiles();

#------------------------------------------------------------------------------
sub check_bin_file {
    my ( $got_file, $exp_file ) = @_;
    local $Test::Builder::Level = $Test::Builder::Level + 1;

    my $got_bin = path($got_file)->slurp_raw;
    my $exp_bin = path($exp_file)->slurp_raw;
    note "binary diff expected ($exp_file) got ($got_file)";
    eq_or_dump_diff( $exp_bin, $got_bin, "binary files are equal" );

    ( Test::More->builder->is_passing ) or die;
}

#------------------------------------------------------------------------------
sub check_text_file {
    my ( $got_file, $exp_file ) = @_;
    local $Test::Builder::Level = $Test::Builder::Level + 1;

    ( my $got_text = path($got_file)->slurp ) =~ s/\r\n/\n/g;
    ( my $exp_text = path($exp_file)->slurp ) =~ s/\r\n/\n/g;

    note "text diff expected ($exp_file) got ($got_file)";
    my $diff = diff( \$exp_text, \$got_text, { STYLE => 'Unified' } );
    if ( $diff ne "" ) {
        diag $diff;
        if ( $ENV{DEVELOPER} ) {
            system( "start \"\" WinMergeU.exe " . "$exp_file $got_file" );
        }
    }
    ok $diff eq "", "text files are equal";

    ( Test::More->builder->is_passing ) or die;
}

#------------------------------------------------------------------------------
sub dos2unix {
    my ($file) = @_;
    my $text = path($file)->slurp_raw;
    $text =~ s/\r\n/\n/g;
    path($file)->spew_raw($text);
}

#------------------------------------------------------------------------------
sub capture_ok {
    my ( $cmd, $exp_file ) = @_;
    local $Test::Builder::Level = $Test::Builder::Level + 1;

    run_ok( $cmd . " > ${test}.out 2>&1" );
    dos2unix("${test}.out");
    check_text_file( "${test}.out", $exp_file );

    ( Test::More->builder->is_passing ) or die;
}

#------------------------------------------------------------------------------
sub capture_nok {
    my ( $cmd, $exp_file ) = @_;
    local $Test::Builder::Level = $Test::Builder::Level + 1;

    run_nok( $cmd . " 2> ${test}.err 1>&2" );
    dos2unix("${test}.err");
    check_text_file( "${test}.err", $exp_file );

    ( Test::More->builder->is_passing ) or die;
}

#------------------------------------------------------------------------------
sub run_ok {
    my ($cmd) = @_;
    local $Test::Builder::Level = $Test::Builder::Level + 1;

    $cmd = normalize_command($cmd);
    ok 1,                 "Running: $cmd";
    ok 0 == system($cmd), $cmd;
}

#------------------------------------------------------------------------------
sub run_nok {
    my ($cmd) = @_;
    local $Test::Builder::Level = $Test::Builder::Level + 1;

    $cmd = normalize_command($cmd);
    ok 1,                 "Running: $cmd";
    ok 0 != system($cmd), $cmd;
}

#------------------------------------------------------------------------------
sub unlink_testfiles {
    my (@additional) = @_;
    unlink( <${test}*>, @additional )
        if Test::More->builder->is_passing;
}

#------------------------------------------------------------------------------
# need to normalize slashes in the command only, not in the arguments,
# so that Strawberry Perl is able to start build/Debug/z88dk-z80asm.exe
sub normalize_command {
    my ($cmd) = @_;

    # Split command into tokens safely
    my @tokens = shellwords($cmd);

    # Normalize only the executable path
    if ( $^O eq 'MSWin32' ) {
        my @parts = split( '/', $tokens[0] );
        $tokens[0] = File::Spec->catfile(@parts);
    }

    # Reassemble command
    my $fixed_cmd = join( ' ', @tokens );
    return $fixed_cmd;
}

1;
