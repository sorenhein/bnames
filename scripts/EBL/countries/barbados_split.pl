#!/usr/bin/perl
# Make the Barbados players.txt from the December 2007 MP list and the
# 2025 list of member numbers.
#
# Usage: perl barbados_split.pl players.txt numbers.txt wbf.txt out.txt
#
# In:  players.txt  rank|first_last|MP_total|MP_zonal|MP_national|
#                   MP_local|category   (26 players; "ID" is a rank)
#      numbers.txt  first_last|number
# Out: ID|ID_alt|First|Last|Gender|MP_total|MP_zonal|MP_national|
#      MP_local|category
#
# Players are the 26 of the MP list (in its order) and then everyone
# else in numbers.txt (in its order), one line per person: names are
# the same when they agree in their letters, case ignored (Jim Mc Avoy
# is Jim McAvoy).  The rank is dropped.
#
# Only Barbados numbers are used: six digits starting with 0 (the WBF
# NBO BRB numbers are these).  Other numbers (seven digits, or six
# starting with 1-3) belong to another system and are dropped.  The
# first Barbados number of a person is the ID, a second one ID_alt.
# A player of the MP list without one gets an empty ID; a player only
# in numbers.txt without one is left out.
#
# Names: the last word is the surname; a separate Mc or Mac is joined
# to it (Mac Innes -> MacInnes), and de and Van stay with it.
#
# Gender, in order: %GENDER (the 26 of the MP list, from the WBF file
# where it has them); the WBF player with the same NBO BRB number, if
# the surname agrees; %FEMALE and %MALE; the WBF votes for the first
# given name (4:1); a female ending; else '?'.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

my %GENDER = (
  Tony => 'M', Dave => 'M', Leroy => 'M', Pat => 'F', Michael => 'M',
  Dickie => 'M', Jeffrey => 'M', Colin => 'M', Terry => '?',
  Alan => 'M', Charles => 'M', Roglyn => 'F', Keith => 'M',
  Leslie => 'F', Nan => 'F', Yvonne => 'F', Adelle => 'F',
  Hyacinth => 'F', Ann => 'F', Ian => 'M', Harley => 'M',
  Sylvan => 'M', Norma => 'F', Eleanor => 'F',
);

my %FEMALE = map { $_ => 1 } qw(
  Avis Cherly Deidre Dionne Eithne Hillary HILARY Jilly Jinty Mae
  MaryAnn Rosalyne Shanice Sheryl Sian
);
my %MALE = map { $_ => 1 } qw(
  Akex Allex Alwyne Eustace Gord Horace Ishmail Lesmar Livingston
  MIchael Selvin Torinn Zavier
);

my %PARTICLE = map { $_ => 1 } qw(de De Van van);

die "Usage: perl $0 players.txt numbers.txt wbf.txt out.txt\n"
  unless @ARGV == 4;
my ($in, $numbers, $wbf, $out) = @ARGV;

sub key { my $k = lc shift; $k =~ s/[^a-z]//g; return $k }

# The WBF file: votes per first given name, and BRB numbers.
my (%vote, %brb);
{
  local $/ = '';
  open my $fw, '<', $wbf or die "Cannot read $wbf: $!\n";
  while (my $b = <$fw>) {
    my ($name) = $b =~ /^NAME (.*)$/m;
    my ($g) = $b =~ /^GENDER ([MF])$/m;
    next unless defined $name && defined $g;
    my ($given) = split ' ', $name;
    $vote{$given}{$g}++ if $given =~ /^\p{Lu}\p{Ll}/;
    my ($surname) = $name =~ /((?:\p{Lu}[\p{Lu}'\- ]*)+)$/;
    while ($b =~ /^NBO BRB(\d+)$/mg) {
      push @{$brb{$1 + 0}}, [$g, key($surname // '')];
    }
  }
}

# People in order; each is a hash with the name, numbers and MP.
my (@people, %byKey);

sub person {
  my ($name) = @_;
  $name = join ' ', split ' ', $name;
  my $k = key($name);
  unless ($byKey{$k}) {
    $byKey{$k} = { name => $name, ids => [], mp => undef };
    push @people, $byKey{$k};
  }
  my $p = $byKey{$k};
  # Prefer the form with fewer words (McAvoy over Mc Avoy).
  my $nw = scalar(my @a = split ' ', $name);
  my $pw = scalar(my @b = split ' ', $p->{name});
  $p->{name} = $name if $nw < $pw;
  return $p;
}

open my $fin, '<', $in or die "Cannot read $in: $!\n";
while (my $line = <$fin>) {
  chomp $line;
  next unless $line =~ /\|/;
  my ($rank, $name, @rest) = split /\|/, $line, -1;
  die "Bad line: $line\n" unless @rest == 5;
  my $p = person($name);
  $p->{mp} = \@rest;
}
close $fin;

my $other = 0;
open my $fnum, '<', $numbers or die "Cannot read $numbers: $!\n";
while (my $line = <$fnum>) {
  chomp $line;
  my ($name, $id) = $line =~ /^(.*)\|\s*(\S+)\s*$/ or next;
  if ($id !~ /^0\d{5}$/) {
    $other++;
    next;
  }
  my $p = person($name);
  push @{$p->{ids}}, $id unless grep { $_ eq $id } @{$p->{ids}};
}
close $fnum;

open my $fout, '>', $out or die "Cannot write $out: $!\n";
my ($n, %how, %unsure) = (0);
for my $p (@people) {
  my @ids = @{$p->{ids}};
  next if !@ids && !$p->{mp};
  if (@ids > 2) {
    print "$p->{name}: more than two numbers (@ids), the rest dropped\n";
  }
  print "$p->{name}: no Barbados number, empty ID\n" unless @ids;

  my @w = split ' ', $p->{name};
  my $last = pop @w;
  $last = pop(@w) . $last while @w > 1 && $w[-1] =~ /^(?:Mc|Mac)$/;
  $last = pop(@w) . " $last" while @w > 1 && $PARTICLE{$w[-1]};
  my $first = @w ? join(' ', @w) : '-';
  my $given = $w[0] // '';

  my ($g, $how);
  if ($p->{mp}) { ($g, $how) = ($GENDER{$given} // '?', 'MP list') }
  if (!$g) {
    for my $id (@ids) {
      for my $x (@{$brb{$id + 0} // []}) {
        ($g, $how) = ($x->[0], 'wbf number') if $x->[1] eq key($last);
      }
      last if $g;
    }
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

  my @mp = $p->{mp} ? @{$p->{mp}} : ('', '', '', '', '');
  print $fout join('|', $ids[0] // '', $ids[1] // '', $first, $last,
    $g, @mp), "\n";
  $n++;
}
close $fout;

print "$n players; $other numbers of another system dropped\n";
print "Gender by: ",
  join(', ', map { "$_ $how{$_}" } sort keys %how), "\n";
print "Given names left '?': ",
  join(' ', map { "$_($unsure{$_})" }
    sort { $unsure{$b} <=> $unsure{$a} || $a cmp $b } keys %unsure),
  "\n";
