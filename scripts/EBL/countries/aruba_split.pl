#!/usr/bin/perl
# Split the Aruba list (2025, from bridge.nl) into First and Last, and
# add a rank and a Gender column.
#
# Usage: perl aruba_split.pl players.txt out.txt
#
# In:  first_last|MP_2025
# Out: rank|First|Last|Gender|MP_2025
#
# The list is in order of points (with ties), so the rank is the line
# number.  The surname is the last word with the Dutch particles (van,
# de, der, den) before it; %SURNAME gives Ybeles Smit, and Harm Jan is
# one given name.  The genders are by the given name (none of these
# players is in the WBF file).

use strict;
use warnings;

my %SURNAME = map { $_ => 1 } ('Ybeles Smit');
my %PARTICLE = map { $_ => 1 } qw(van de der den);

my %GENDER = (
  Wim => 'M', Fred => 'M', Coby => 'F', Willem => 'M', Nelly => 'F',
  Annette => 'F', Joke => 'F', Maritza => 'F', Cora => 'F',
  Corrie => 'F', Annemieke => 'F', Harm => 'M', Paulina => 'F',
  Marion => 'F', Jan => 'M', Iola => 'F', Petronella => 'F',
  Marja => 'F',
);

die "Usage: perl $0 players.txt out.txt\n" unless @ARGV == 2;
my ($in, $out) = @ARGV;

open my $fin, '<', $in or die "Cannot read $in: $!\n";
open my $fout, '>', $out or die "Cannot write $out: $!\n";

my $n = 0;
while (my $line = <$fin>) {
  chomp $line;
  next unless $line =~ /\|/;
  my ($name, $mp) = split /\|/, $line, -1;
  die "Bad line: $line\n" unless defined $mp;
  $n++;

  my @w = split ' ', $name;
  my $last = pop @w;
  if (@w > 1 && $SURNAME{"$w[-1] $last"}) { $last = pop(@w) . " $last" }
  $last = pop(@w) . " $last" while @w > 1 && $PARTICLE{$w[-1]};
  my $first = join ' ', @w;

  my $g = $GENDER{$w[0]} // '?';
  print "$name: gender unknown\n" if $g eq '?';
  print $fout join('|', $n, $first, $last, $g, $mp), "\n";
}
close $fout;
print "$n players\n";
