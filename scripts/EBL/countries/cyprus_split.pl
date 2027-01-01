#!/usr/bin/perl
# Split the Cyprus (bridgewebs) list into rank, First, Last and a
# guessed Gender.
# Usage: perl cyprus_split.pl players.txt out.txt
# In:  first_last|tournaments|average_webs
# Out: rank|First|Last|Gender|tournaments|average_webs
# Rank: average_webs high to low, then more tournaments, then name.
# Last = last word, First = the rest, except for %SPLIT.  Gender by
# hand from the given name (%FEMALE, %UNSURE), else M.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

# Three-word names and fixes: [First, Last].  The WBF has HECHT-JOHANSEN and
# Mei REES.
my %SPLIT = (
  'Deborah Caulfield Browne' => ['Deborah', 'Caulfield Browne'],
  'Gitte Hecht Johansen' => ['Gitte', 'Hecht Johansen'],
  'Mei Yeung Rees' => ['Mei Yeung', 'Rees'],
  'George Georghiades' => ['George', 'Georgiades'],  # by hand
);

my %FEMALE = map { $_ => 1 } qw(Aleksandra Alexandra Andrie Angelina
  Annita Aphrodite Carol Catherine Chryso Debbie Deborah Eleni
  Elizaveta Eszter Freddy Frosso Geraldine Gill Gitte Ilona Jane Jaqui
  Joanne Katalin Leishia Lelia Lillian Liz Mania Maria Marilyn Maro
  Mary May Mei Monika Pauline Pola Rena Ria Rosie Suzanne Talia
  Tatiana Tintin Valerie);
# Freddy Galatopoulou: the Greek -ou surname form is female.
# Tintin Aye-Hijmans: Tin Tin Aye is a Burmese female name.
my %UNSURE = map { $_ => 1 } qw();  # Huaiyu (Fan): M, by hand

my ($in, $out) = @ARGV;
die "Usage: $0 players.txt out.txt\n" unless defined $out;
open my $fi, '<', $in or die "$in: $!\n";

my @rows;
while (my $line = <$fi>) {
  chomp $line;
  next if $line eq '';
  my ($name, $tourn, $avg) = split /\|/, $line, -1;
  my ($first, $last);
  if ($SPLIT{$name}) { ($first, $last) = @{$SPLIT{$name}} }
  else {
    my @w = split ' ', $name;
    $last = pop @w;
    $first = join ' ', @w;
  }
  my ($given) = split ' ', $first;
  my $g = $UNSURE{$given} ? '?' : $FEMALE{$given} ? 'F' : 'M';
  push @rows, [$first, $last, $g, $tourn, $avg, $name];
}

my @sorted = sort {
  $b->[4] <=> $a->[4] || $b->[3] <=> $a->[3] || $a->[5] cmp $b->[5]
} @rows;

open my $fo, '>', $out or die "$out: $!\n";
my $rank = 0;
for my $r (@sorted) {
  print $fo join('|', ++$rank, @{$r}[0 .. 4]), "\n";
}
