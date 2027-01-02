#!/usr/bin/perl
# Split the Martinique list (end of 2005) into First and Last and add
# a Gender column.  The Saint Lucia list of the same date has the same
# format and is done the same way.
#
# Usage: perl martinique_split.pl players.txt out.txt
#
# In:  rank|MP_total|MP_zonal|MP_national|MP_local|first_last|category
#      (a header line "Rank|..." is skipped)
# Out: rank|MP_total|MP_zonal|MP_national|MP_local|First|Last|Gender|
#      category
#
# The last word is the surname, with a De before it; %SURNAME gives
# the two-word surnames of Martinique (Pierre Francois, Jean Baptiste).
# The gender comes from the first given name that is not an initial,
# by %GENDER (checked against the WBF file where it has the player).
# A trailing SL (Irvin Smith SL in Saint Lucia) is a note and dropped.

use strict;
use warnings;

my %SURNAME = map { $_ => 1 } ('Pierre Francois', 'Jean Baptiste');

my %GENDER = (
  Antoine => 'M', Roger => 'M', Guy => 'M', Jean => 'M', Martine => 'F',
  Louis => 'M', 'Marie-Luce' => 'F', Christophe => 'M', Laurent => 'M',
  Georges => 'M', Aymeric => 'M', Vic => 'M', Solita => 'F',
  Daniel => 'M', Nicolette => 'F', Alain => 'M', Michele => 'F',
  Bernard => 'M', Phillipe => 'M', Liliane => 'F', Yves => 'M',
  Thibaut => 'M', Philippe => 'M', Robert => 'M', Christiane => 'F',
  Perrine => 'F', Nicolai => 'M', Serge => 'M', Monique => 'F',
  Frederique => 'F', Francoise => 'F', Gerard => 'M', Simone => 'F',
  Albert => 'M', Michel => 'M', Denise => 'F', Felix => 'M',
  Colette => 'F', Lucienne => 'F', Eujene => 'M', Charles => 'M',
  Maryse => 'F', 'Jean-Michel' => 'M', Olivier => 'M', Caroline => 'F',
  Jeannie => 'F', Patrick => 'M', Christine => 'F', Edmond => 'M',
  Yvonne => 'F',
  # Saint Lucia
  Katherine => 'F', Johnson => 'M', Mario => 'M', Emmanuel => 'M',
  Dexter => 'M', Julie => 'F', Walter => 'M', George => 'M',
  Rosa => 'F', Marjorie => 'F', June => 'F', Jackie => '?',
  Hermione => 'F', Irvin => 'M', Ian => 'M', Naomi => 'F',
  Keverne => 'M',
);

die "Usage: perl $0 players.txt out.txt\n" unless @ARGV == 2;
my ($in, $out) = @ARGV;

open my $fin, '<', $in or die "Cannot read $in: $!\n";
open my $fout, '>', $out or die "Cannot write $out: $!\n";

my $n = 0;
while (my $line = <$fin>) {
  chomp $line;
  next if $line !~ /\|/ || $line =~ /^Rank\|/;
  my @f = split /\|/, $line, -1;
  die "Bad line: $line\n" unless @f == 7;
  my ($name, $cat) = @f[5, 6];

  $name =~ s/\s+SL$//;
  my @w = split ' ', $name;
  my $last = pop @w;
  if (@w > 1 && $SURNAME{"$w[-1] $last"}) { $last = pop(@w) . " $last" }
  $last = pop(@w) . " $last" if @w > 1 && $w[-1] eq 'De';
  my $first = join ' ', @w;

  my ($given) = grep { !/^\p{Lu}\.$/ } @w;
  my $g = $GENDER{$given // ''} // '?';
  print "$name: gender unknown\n" if $g eq '?';

  print $fout join('|', @f[0 .. 4], $first, $last, $g, $cat), "\n";
  $n++;
}
close $fout;
print "$n players\n";
