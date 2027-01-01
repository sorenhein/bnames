#!/usr/bin/perl
# Split the Polish list (PZBS / Cezar player pages) into First, Last
# and a guessed Gender, and add an overall rank.
#
# Usage: perl poland_split.pl players.txt wbf.txt out.txt flags.txt
#
# In:  ID|First Last|region|category|factor|MPM_rank|PM_rank|
#      aPKL_rank|PKL_rank          (a missing rank is "−", U+2212)
# Out: rank|ID|First|Last|Gender|region|category|factor|MPM_rank|
#      PM_rank|aPKL_rank|PKL_rank
#
# Rank: players with an aPKL rank first, in that order; then those
# with a PKL rank, in PKL order; then those with only a PM rank, in
# PM order; then the rest, by ID.  Ties are broken by PKL rank, PM
# rank and ID, so the rank is 1, 2, 3, ... without ties.
#
# Names: a missing space before the surname (AgnieszkaŻebrowska) is
# put back.  The last word is the surname, with particles (de, van,
# der, den, di) before it.
#
# Gender, in order: %MANUAL by ID; the WBF player with this NBO POL
# number if the surname agrees; the first given name (%FEMALE, %MALE,
# else -a is F and the rest M); an adjectival surname (-ska, -cka,
# -dzka F; -ski, -cki, -dzki M).  CHECK lines go to the flags file
# where the surname and the given name disagree.

use strict;
use warnings;
use utf8;

binmode STDOUT, ':utf8';
binmode STDERR, ':utf8';

die "Usage: $0 players.txt wbf.txt out.txt flags.txt\n" unless @ARGV == 4;
my ($pfile, $wfile, $ofile, $ffile) = @ARGV;

my %MANUAL = ();

# Whole names by ID: [First, Last].
my %FIX = (
  '22388' => ['Małgorzata Urszula', 'Ławicka-van der Veen'],
);

my %PARTICLE = map { $_ => 1 } qw(de van der den di von da du);

# Given names ending in -a that are male.
my %MALE = map { $_ => 1 } qw(
  Kuba Illia Ilya Mikita Mykola Kosma Dima Luca Andrea Nikita
);

# Given names not ending in -a that are female.
my %FEMALE = map { $_ => 1 } qw(
  Miriam Zsofi Uschi Ulrike Stephanie Sophie Sabine Rachel Nikole
  Nicole Muriel Montserrat Marie Kirsten Kathrin Karen Juste Juliette
  Jennifer Inez Giedre Gertraud Elisabeth Eline Chantal Cathy Alison
  Anke Ruth Rut Noemi Nel Carmen Dagmar Ingrid Abigail
);

# Given names that decide nothing (unknown or either).
my %UNSURE = map { $_ => 1 } qw(Sumi Veri Sais Gen Kai Weronik Nasza);

sub ascii
{
  my $s = lc shift;
  $s =~ tr/ąćęłńóśźżäöüéè/acelnoszzaouee/;
  $s =~ s/[^a-z]//g;
  return $s;
}

# WBF: Polish players by NBO number (leading zeros dropped).
my %wbf_by_id;
{
  local $/ = '';
  open my $w, '<:utf8', $wfile or die "$wfile: $!";
  while (my $b = <$w>)
  {
    next unless $b =~ /^COUNTRY Poland$/m;
    my ($name) = $b =~ /^NAME (.*)$/m;
    my ($g) = $b =~ /^GENDER (\S+)/m;
    next unless defined $name && defined $g;
    my @sur = grep { /^\p{Lu}[\p{Lu}'-]+$/ } split ' ', $name;
    while ($b =~ /^NBO POL(\d+)$/mg)
    {
      push @{$wbf_by_id{$1 + 0}}, { g => $g,
        sur => ascii(join '', @sur) };
    }
  }
}

open my $fl, '>:utf8', $ffile or die "$ffile: $!";

my (@rows, %stat);
open my $p, '<:utf8', $pfile or die "$pfile: $!";
while (<$p>)
{
  s/\r?\n$//;
  next if $_ eq '';
  my @c = split /\|/, $_, -1;
  die "Bad line $.: $_\n" unless @c == 9;
  my ($id, $name) = @c[0, 1];

  $name =~ s/(\p{Ll})(\p{Lu})/$1 $2/g;
  my @w = split ' ', $name;
  my @l = (pop @w);
  unshift @l, pop @w while @w > 1 && $PARTICLE{$w[-1]};
  my ($first, $last) = (join(' ', @w), join(' ', @l));
  ($first, $last) = @{$FIX{$id}} if $FIX{$id};
  $first =~ s/(?<!\S)(\p{Lu})(?=\s|$)/$1./g;    # Jerzy P -> Jerzy P.

  my ($g, $how) = gender($id, $first, $last);
  $stat{"gender $g by $how"}++;

  push @rows, [$id, $first, $last, $g, @c[2 .. 8]];
}

# The overall rank.
sub num { my $v = shift; return $v =~ /^\d+$/ ? $v : undef; }

for my $r (@rows)
{
  my ($mpm, $pm, $apkl, $pkl) = map { num($_) } @$r[7 .. 10];
  my ($tier, $key) =
    defined $apkl ? (1, $apkl) :
    defined $pkl ? (2, $pkl) :
    defined $pm ? (3, $pm) : (4, 0);
  $r->[11] = [$tier, $key, $pkl // 1e9, $pm // 1e9, $r->[0]];
  $stat{"rank tier $tier"}++;
}

my @sorted = sort
{
  my ($x, $y) = ($a->[11], $b->[11]);
  $x->[0] <=> $y->[0] || $x->[1] <=> $y->[1] || $x->[2] <=> $y->[2] ||
  $x->[3] <=> $y->[3] || $x->[4] cmp $y->[4]
} @rows;

my %rank;
$rank{$sorted[$_]->[0]} = $_ + 1 for 0 .. $#sorted;

open my $out, '>:utf8', $ofile or die "$ofile: $!";
for my $r (@rows)
{
  print $out join('|', $rank{$r->[0]}, @$r[0 .. 10]), "\n";
}
close $out;

print STDERR "$_: $stat{$_}\n" for sort keys %stat;

sub gender
{
  my ($id, $first, $last) = @_;
  return ($MANUAL{$id}, 'manual') if exists $MANUAL{$id};

  for my $e (@{$wbf_by_id{$id + 0} // []})
  {
    next unless $e->{sur} eq ascii($last);
    return ($e->{g}, 'WBF number') if $e->{g} eq 'M' || $e->{g} eq 'F';
  }

  # The last part of a double surname decides.
  my ($tail) = $last =~ /([^\s-]+)$/;
  my $sg = $tail =~ /(sk|ck|dzk)a$/ ? 'F' :
    $tail =~ /(sk|ck|dzk)i$/ ? 'M' : '';

  my ($gn) = grep { length > 1 && !/\.$/ } split ' ', $first;
  my $ng = '';
  if (defined $gn && !$UNSURE{$gn})
  {
    $ng = $FEMALE{$gn} ? 'F' : $MALE{$gn} ? 'M' :
      $gn =~ /a$/ ? 'F' : 'M';
  }

  # The given name wins: -ska is also a noun ending (Gąska, Miska),
  # and some women have the male form (Maria Szajdakowski).
  if ($sg && $ng && $sg ne $ng)
  {
    print $fl "CHECK\t$id\t$first $last\tsurname $sg, given name $ng\n";
    return ($ng, 'given name');
  }
  return ($ng, 'given name') if $ng;
  return ($sg, 'surname') if $sg;
  print $fl "UNKNOWN\t$id\t$first $last\n";
  return ('?', 'nothing');
}
