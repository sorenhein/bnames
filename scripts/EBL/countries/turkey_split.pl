#!/usr/bin/perl
# Split the Turkish list (mp.tbricfed.org.tr lifetime ranking) into
# First, Last and a guessed Gender.
#
# Usage: perl turkey_split.pl players.txt wbf.txt out.txt flags.txt
#
# In:  rank|ID|FIRST LAST|city|MP_sum  (capitals, CRLF)
# Out: rank|ID|First|Last|Gender|city|MP_sum  (LF), ranks numbered
# 1, 2, ... by line after %SKIP.
#
# Names: the last word is the surname, with particles (van, de, ...)
# before it in foreign names.  Turkish capitals are lowered with
# I -> ı and İ -> i.  Foreign names (a "(Country)" or "(Bilinmiyor)"
# city and none of İ, Ç, Ğ, Ö, Ş, Ü in the name, or in %FOREIGN) lower
# both to i.
# An initial glued to the next word (M.AHMET) gets a space.
#
# The site appends a stray K to many surnames (YILMAZK, ÖZTÜRKK).
# It is dropped when
#   - the WBF player with this NBO number has the surname without it;
#   - the word ends in KK;
#   - the word without K is a surname in the list at least as often;
#   - the K follows a consonant other than R or C (ŞENK, SAYANK);
#   - the K follows a vowel + R, and the word is not a -TÜRK, -TURK,
#     -BERK, -ERK name etc. (SÜNGERK, BAYINDIRK).
# Every dropped K is written to the flags file.
#
# Gender, in order: %MANUAL by ID; the WBF player with this NBO number;
# the first full given name in %FEMALE / %MALE; WBF votes of Turkish
# players with that given name (4:1); the same for the next given name;
# else '?'.  CHECK lines go to the flags file where the WBF votes
# disagree with the lists.

use strict;
use warnings;
use utf8;

binmode STDOUT, ':utf8';
binmode STDERR, ':utf8';

die "Usage: $0 players.txt wbf.txt out.txt flags.txt\n" unless @ARGV == 4;
my ($pfile, $wfile, $ofile, $ffile) = @ARGV;

# Hand choices, by ID.
my %MANUAL = (
  '890154' => 'F', '890335' => 'M', '890425' => 'F', '890437' => 'F',
  '890438' => 'F', '890440' => 'M');

# Whole names to put in place of the list's, by ID: [Last, First].
my %FIX = (
  '344336' => ['Debayar', 'Beki'],       # BEKİ DE.BAYAR
  '890442' => ['Freddy', 'Elwindra'],    # ELWİNDRA ???????
  '240014' => ['Tanrıverdi', 'Hüseyin'], # HÜSEYİN TANRIVERDİ O
  '341503' => ['Eskinazi', 'Nesim'],    # NESİM ESKİNAZ
  '341509' => ['Yalman', 'Gracia'],     # GRASİA YALMAN
);

# IDs to leave out (no surname).
my %SKIP = map { $_ => 1 } qw(890424 890429);

# Surnames ending in K that are real although the rules would drop it.
my %KEEP_K = map { $_ => 1 } qw(ERK);

# Surnames whose K is an artifact although the rules would keep it.
my %DROP_K = map { $_ => 1 } qw(FISHERK MILLERK RHODES-FISHERK SARFATIK);

# Foreign names with a Turkish city, by ID: I is i, not ı.
my %FOREIGN = map { $_ => 1 } qw(
  063385 063620 160337 210166 340447 340448 342262 343037 344903
  350694 350736 351403 480327 480432 480433 480600 480665 890144
  890145 890480);

my %PARTICLE = map { $_ => 1 }
  qw(VAN DEN DER DE DI DA DU DEL DELLA VON LA LE TEN TER);

our (%FEMALE, %MALE, %BOTH);
require "$ENV{HOME}/projects/Bnames/scripts/EBL/countries/turkey_names.pl";

sub ascii
{
  my $s = lc shift;
  $s =~ tr/çğıöşüâîûéèëáàíóú/cgiosuaiueeeaaiou/;
  $s =~ s/i̇/i/g;
  $s =~ s/[^a-z]//g;
  return $s;
}

sub lower_tr
{
  my ($w, $foreign) = @_;
  if ($foreign)
  {
    $w =~ tr/Iİ/ii/;
  }
  else
  {
    $w =~ tr/Iİ/ıi/;
  }
  return lc $w;
}

sub cap_tr
{
  my ($w, $foreign) = @_;
  my $l = lower_tr($w, $foreign);
  # Capitalize after the start, a hyphen or an apostrophe-free start.
  $l =~ s/(^|-)(\p{L})/$1 . upper_tr($2)/ge;
  return $l;
}

sub upper_tr
{
  my $c = shift;
  return 'İ' if $c eq 'i';
  return 'I' if $c eq 'ı';
  return uc $c;
}

# WBF: Turkish players, by NBO number, and votes by given name.
my (%wbf_by_id, %votes);
{
  local $/ = '';
  open my $w, '<:utf8', $wfile or die "$wfile: $!";
  while (my $b = <$w>)
  {
    next unless $b =~ /^COUNTRY Turkiye$/m;
    my ($name) = $b =~ /^NAME (.*)$/m;
    my ($g) = $b =~ /^GENDER (\S+)/m;
    next unless defined $name;
    $g //= '?';
    my @w = split ' ', $name;
    my @given = grep { !/^[A-ZÇĞİÖŞÜ]{2,}$/ && !/^\(/ } @w;
    my @sur = grep { /^[A-Z][A-Z'-]+$/ || /^Mc[A-Z]+$/ } @w;
    if ($b =~ /^NBO TUR(\d+)$/m)
    {
      # Numbers without leading zeros: WBF drops them.
      push @{$wbf_by_id{$1 + 0}}, { name => $name, g => $g,
        sur => ascii(join '', @sur) };
    }
    next unless $g eq 'M' || $g eq 'F';
    if (@given && $given[0] !~ /\.$/)
    {
      for my $part (split /-/, $given[0])
      {
        $votes{ascii($part)}{$g}++;
        last;
      }
    }
  }
}

# The list, first pass: surname counts for the K rule.
my @rows;
my %last_count;
{
  open my $p, '<:utf8', $pfile or die "$pfile: $!";
  while (<$p>)
  {
    s/\r?\n$//;
    next if $_ eq '';
    my @c = split /\|/, $_, -1;
    die "Bad line $.: $_\n" unless @c == 5;
    push @rows, \@c;
    my @w = split ' ', $c[2];
    $last_count{$w[-1]}++;
  }
}

open my $fl, '>:utf8', $ffile or die "$ffile: $!";
open my $out, '>:utf8', $ofile or die "$ofile: $!";

my %stat;

my $nrank = 0;
for my $r (@rows)
{
  my (undef, $id, $name, $city, $mp) = @$r;
  next if $SKIP{$id};
  my $rank = ++$nrank;
  my $foreign = $FOREIGN{$id} ||
    ($city =~ /^\(/ && $name !~ /[İÇĞÖŞÜ]/);

  my ($last, $first);
  if (exists $FIX{$id})
  {
    ($last, $first) = @{$FIX{$id}};
  }
  else
  {
    my $n = $name;
    $n =~ s/\?+//g;
    $n =~ s/\.(?=\S)/. /g;
    my @w = split ' ', $n;

    # The stray K.
    my $lw = $w[-1];
    my $why = drop_k($lw, $id);
    if ($why)
    {
      chop $w[-1];
      print $fl "K\t$id\t$lw -> $w[-1]\t$why\n";
      $stat{"K dropped: $why"}++;
    }

    my @l = (pop @w);
    while (@w > 1 && $PARTICLE{$w[-1]} && $foreign)
    {
      unshift @l, pop @w;
    }
    if (! @w)
    {
      # A single name (the rest was ???): the program flags it either
      # way, and as a given name it still gives a gender.
      @w = @l;
      @l = ();
    }
    my @lc = map { $PARTICLE{$_} && $_ ne $l[-1] ?
      lower_tr($_, 1) : cap_tr($_, $foreign) } @l;
    $last = join ' ', @lc;
    $first = join ' ', map { cap_tr($_, $foreign) } @w;
  }

  my ($g, $how) = gender($id, $first, $last);
  $stat{"gender $g by $how"}++;

  print $out join("|", $rank, $id, $first, $last, $g, $city, $mp), "\n";
}

close $out;

print STDERR "$_: $stat{$_}\n" for sort keys %stat;

sub drop_k
{
  my ($w, $id) = @_;
  return '' unless $w =~ /K$/;
  my $stem = substr($w, 0, -1);
  return '' if $KEEP_K{$w};
  return 'listed' if $DROP_K{$w};
  if (!$ENV{NO_WBF_K})
  {
    for my $e (@{$wbf_by_id{$id + 0} // []})
    {
      return 'WBF' if $e->{sur} eq ascii($stem);
      return '' if $e->{sur} eq ascii($w);
    }
  }
  return 'KK' if $w =~ /KK$/;
  return '-OĞLU' if $w =~ /O[ĞG]LUK$/;
  my $cs = $last_count{$stem} // 0;
  return 'stem' if $cs && $cs >= $last_count{$w};
  return 'consonant'
    if $stem =~ /[BÇDFGĞHJLMNPSŞTVYZ]$/ && $stem !~ /(LENK|DENK)$/
      && length($stem) > 2;
  if ($stem =~ /[AEIİOÖUÜ]R$/ && length($stem) > 3)
  {
    return '' if $w =~ /(TÜRK|TURK|BERK|ERK|MARK|ÇARK)$/;
    return 'vowel+R';
  }
  return '';
}

sub gender
{
  my ($id, $first, $last) = @_;
  return ($MANUAL{$id}, 'manual') if exists $MANUAL{$id};

  # The WBF player with this number, if the surname agrees (two WBF
  # players may share a number).
  for my $e (@{$wbf_by_id{$id + 0} // []})
  {
    next unless $e->{sur} eq ascii($last);
    return ($e->{g}, 'WBF number') if $e->{g} eq 'M' || $e->{g} eq 'F';
  }

  my @given = grep { !/\.$/ && length > 1 } split ' ', $first;
  for my $gn (@given)
  {
    my $k = ascii($gn);
    next if $BOTH{$k};
    my $v = $votes{$k} // {};
    my ($m, $f) = ($v->{M} // 0, $v->{F} // 0);
    my $list = $FEMALE{$k} ? 'F' : $MALE{$k} ? 'M' : '';
    if ($list)
    {
      my $other = $list eq 'F' ? $m : $f;
      my $same = $list eq 'F' ? $f : $m;
      print $fl "CHECK\t$id\t$first\tlist $list, WBF M $m F $f\n"
        if $other > $same;
      return ($list, 'list');
    }
    if ($m + $f >= 1)
    {
      return ('M', 'WBF votes') if $m >= 4 * $f;
      return ('F', 'WBF votes') if $f >= 4 * $m;
      print $fl "SPLIT\t$id\t$first\t$gn: WBF M $m F $f\n";
      next;
    }
    return ('M', 'default');
  }
  print $fl "UNKNOWN\t$id\t$first\n";
  return ('?', 'nothing');
}
