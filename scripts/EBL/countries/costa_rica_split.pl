#!/usr/bin/perl
# Split the Costa Rica list (Dec 2007) into First, Last and a guessed
# Gender.
# Usage: perl costa_rica_split.pl players.txt out.txt
# In:  rank|MP_total|MP_zonal|MP_national|MP_local|first_last|category
# Out: rank|MP_total|MP_zonal|MP_national|MP_local|First|Last|Gender|
#      category
# First = the first word, with the next one if either is an initial
# (C. Curtis, Karin S., M. Antonieta); Last = the rest, so Spanish
# double surnames stay together (Lobo Segura).  Gender by hand from
# the given name (%FEMALE, %UNSURE), else M.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

my %FEMALE = map { $_ => 1 } qw(Amalia Amy Anita Anneke Bertha Celia
  Connie Diane Doris Florita Frani Fukuko Gloria Guita Hedy Ina
  Isabelle Jean Jo Karen Karin Katarzyna Lili Lilia Lisa Marjorie
  Maria Miriam Nora Norma Patricia Pepita Pilar Ria Ruth Sara Shula
  Sigrid Susan
  Ulla Viviane Antonieta);
# Patricia Miranda: F in the WBF file.
my %UNSURE = map { $_ => 1 } qw(Lee Mij Misha Roni);

# Names changed by hand: the source name, then [First, Last].
my %FIX = (
  'Pat Miranda' => ['Patricia', 'Miranda'],
  'M. Antonieta Mellado Fresard' =>
    ['Maria Antonieta', 'Mellado Fresard'],
);

my ($in, $out) = @ARGV;
die "Usage: $0 players.txt out.txt\n" unless defined $out;
open my $fi, '<', $in or die "$in: $!\n";
open my $fo, '>', $out or die "$out: $!\n";

while (my $line = <$fi>) {
  chomp $line;
  next if $line eq '';
  my @f = split /\|/, $line, -1;
  my ($first, $last);
  if ($FIX{$f[5]}) { ($first, $last) = @{$FIX{$f[5]}} }
  else {
    my @w = split ' ', $f[5];
    my $n = ($w[0] =~ /^\p{Lu}\.$/ || ($w[1] // '') =~ /^\p{Lu}\.$/)
      ? 2 : 1;
    $first = join ' ', @w[0 .. $n - 1];
    $last = join ' ', @w[$n .. $#w];
  }
  my ($given) = grep { !/^\p{Lu}\.$/ } split ' ', $first;
  my $g = $UNSURE{$given} ? '?' : $FEMALE{$given} ? 'F' : 'M';
  print $fo join('|', @f[0 .. 4], $first, $last, $g, $f[6]), "\n";
}
