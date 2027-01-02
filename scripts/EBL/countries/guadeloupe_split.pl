#!/usr/bin/perl
# Split the Guadeloupe list into First and Last, and add a rank and a
# Gender column.
#
# Usage: perl guadeloupe_split.pl players.txt out.txt
#
# In:  first_LAST (one name per line, in rough order of strength)
# Out: rank|First|Last|Gender
#
# The rank is the line number.  The surname is the run of words in
# capitals at the end, put into Title Case (GRENIÉ -> Grenié).  The
# genders are by the given name, checked against the WBF file, which
# has most of these players (Dominique Gerin is M there).

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

my %GENDER = (
  Dominique => 'M', Jean => 'M', Charles => 'M', 'François' => 'M',
  Olivier => 'M', 'Frédéric' => 'M', Jany => 'F', Philippe => 'M',
  Sophie => 'F', Luc => 'M', Chantal => 'F', Patrick => 'M',
  Jocelyne => 'F', Anny => 'F', Eugene => 'M', Regis => 'M',
  'Gérard' => 'M', 'Françoise' => 'F', 'René' => 'M', 'Michèle' => 'F',
  Albert => 'M', Roselyne => 'F', Christine => 'F', Jacqueline => 'F',
  Sylviane => 'F', Marie => 'F', Patricia => 'F', Colelle => 'F',
);

die "Usage: perl $0 players.txt out.txt\n" unless @ARGV == 2;
my ($in, $out) = @ARGV;

open my $fin, '<', $in or die "Cannot read $in: $!\n";
open my $fout, '>', $out or die "Cannot write $out: $!\n";

my $n = 0;
while (my $line = <$fin>) {
  chomp $line;
  next unless $line =~ /\S/;
  $n++;
  my @w = split ' ', $line;
  my @s;
  unshift @s, pop @w while @w > 1 && $w[-1] !~ /\p{Ll}/;
  my $last = join ' ',
    map { join '-', map { ucfirst lc } split /-/ } @s;
  my $first = join ' ', @w;

  my $g = $GENDER{$w[0]} // '?';
  print "$line: gender unknown\n" if $g eq '?';
  print $fout join('|', $n, $first, $last, $g), "\n";
}
close $fout;
print "$n players\n";
