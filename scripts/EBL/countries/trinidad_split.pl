#!/usr/bin/perl
# Split the Trinidad and Tobago list (about 2005) into First and Last
# and add a Gender column.
#
# Usage: perl trinidad_split.pl players.txt wbf.txt out.txt
#
# In:  rank|first_last|MP_sum
# Out: rank|First|Last|Gender|MP_sum
#
# The ranks of the list have ties; as it is in order, the rank is
# renumbered 1, 2, ...  Dr Hugh Spicer (rank 82) is the Hugh Spicer of
# rank 23 again and is left out.
#
# Names: a bare initial gets a dot.  The last
# word is the surname, extended backwards over De, La, Dos, Van and
# over the words of %SURNAME (Fung Kee Fung, Koon How, Young Lai); a
# separate Mc is joined to it (Mc Intosh -> McIntosh).
#
# Gender, in order: a WBF player of Trinidad and Tobago with the same
# surname and first given name; %FEMALE and %MALE; the WBF votes for
# the first given name (4:1); a female ending; else '?'.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

my %SURNAME = map { $_ => 1 } ('Fung Kee Fung', 'Koon How', 'Young Lai');
my %PARTICLE = map { $_ => 1 } qw(De La Dos Van);

my %FEMALE = map { $_ => 1 } qw(
  Angie Jackie Florrie Gail Joy Jacqui Lyris Rica Germaine Kitty
  Ailsa Funglan Peta Cisslyn Shameen Myroon Maywa Colleen Patty Vede
  Ena Sally Cynthia Elsa Beverly Diane Alana Kalifa
);
my %MALE = map { $_ => 1 } qw(
  Bal Deen Ramdeen Samlal Kalamazad Winthrop Swami Kayam Otto Emile
  Esmond Dick Bashir Boysie Michal Woody Nagamuttu Esau Vasudev
  Pernel Jawaheerlal Rex Ossie Dev Kishore Mikhail Raffique Neil
  Herman Shamshad Mahendra Ramesh Clifford Gene Moy Marcian Maurice
  Hamid Shazam Imran Albert Amar Krishna Rasheed Mohan Fred Steve
  Antonio Chris Barry Sydney Nicky Clayton Horace
);

die "Usage: perl $0 players.txt wbf.txt out.txt\n" unless @ARGV == 3;
my ($in, $wbf, $out) = @ARGV;

sub key { my $k = lc shift; $k =~ s/[^a-z]//g; return $k }

# The WBF file: votes per first given name, and the TTO players.
my (%vote, %tto);
{
  local $/ = '';
  open my $fw, '<', $wbf or die "Cannot read $wbf: $!\n";
  while (my $b = <$fw>) {
    my ($name) = $b =~ /^NAME (.*)$/m;
    my ($g) = $b =~ /^GENDER ([MF])$/m;
    next unless defined $name && defined $g;
    my ($given) = split ' ', $name;
    $vote{$given}{$g}++ if $given =~ /^\p{Lu}\p{Ll}/;
    next unless $b =~ /^COUNTRY(?:_DEPRECATED)? Trinidad and Tobago$/m;
    my ($surname) = $name =~ /((?:\p{Lu}[\p{Lu}'\- ]*)+)$/;
    $tto{key($given) . '|' . key($surname // '')} = $g;
  }
}

open my $fin, '<', $in or die "Cannot read $in: $!\n";
open my $fout, '>', $out or die "Cannot write $out: $!\n";

my ($n, %how, %unsure) = (0);
while (my $line = <$fin>) {
  chomp $line;
  next unless $line =~ /\|/;
  my ($rank, $name, $mp) = split /\|/, $line, -1;
  die "Bad line: $line\n" unless defined $mp;
  if ($name eq 'Dr Hugh Spicer') {
    print "$rank $name: left out\n";
    next;
  }
  $n++;

  my @w = split ' ', $name;
  s/^(\p{Lu})$/$1./ for @w;
  my $last = pop @w;
  for my $k (2, 1) {
    next unless @w > $k;
    my $cand = join ' ', @w[-$k .. -1], $last;
    next unless $SURNAME{$cand};
    splice @w, -$k;
    $last = $cand;
    last;
  }
  $last = pop(@w) . $last while @w > 1 && $w[-1] eq 'Mc';
  $last = pop(@w) . " $last" while @w > 1 && $PARTICLE{$w[-1]};
  my $first = join ' ', @w;
  my $given = $w[0];

  my ($g, $how);
  if (defined(my $x = $tto{key($given) . '|' . key($last)})) {
    ($g, $how) = ($x, 'wbf');
  }
  if (!$g) {
    if ($FEMALE{$given}) { ($g, $how) = ('F', 'list') }
    elsif ($MALE{$given}) { ($g, $how) = ('M', 'list') }
  }
  if (!$g && $vote{$given}) {
    my $m = $vote{$given}{M} // 0;
    my $fm = $vote{$given}{F} // 0;
    if ($fm >= 4 * $m) { ($g, $how) = ('F', 'votes') }
    elsif ($m >= 4 * $fm) { ($g, $how) = ('M', 'votes') }
  }
  if (!$g && $given =~ /(?:[^k]a|ine|elle|ette|lyn|lene|een|ene)$/) {
    ($g, $how) = ('F', 'ending');
  }
  if (!$g) {
    ($g, $how) = ('?', 'none');
    $unsure{$given}++;
  }
  $how{$how}++;

  print $fout join('|', $n, $first, $last, $g, $mp), "\n";
}
close $fout;

print "$n players\n";
print "Gender by: ",
  join(', ', map { "$_ $how{$_}" } sort keys %how), "\n";
print "Given names left '?': ",
  join(' ', sort keys %unsure), "\n";
