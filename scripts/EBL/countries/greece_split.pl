# Greece: split first_last into First|Last, guess Gender, write MP_sum
# without the thousands dots.
# Usage: perl greece_split.pl players.txt wbf.txt out.txt flags.txt
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($in, $wbf, $out, $flags) = @ARGV;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Rows whose Latin name is still Greek, written by hand.
my %FIX = (
  '07517' => ['Afroditi', 'Lovely'],
  '09513' => ['Mimi', 'Naughton'],
  '09772' => ['Niki', 'Sokolov'],
  '09822' => ['Norma', 'El Khoury'],
  '10223' => ['Patritsia', 'Nikolaou Macy'],
  '11344' => ['Ioannis', 'Tsianos'],
  '14806' => ['Theodora', 'Glykioti'],
  '16221' => ['Anastasia', 'Sakellariou'],
  '17906' => ['Efi', 'Andreadi'],
);
my %MANUAL = (qw(
  01577 M 02785 F 03579 F 03625 F 03659 F 04503 F 05675 M 07403 M
  07812 M 08852 F 09407 F 09661 M 10357 F 11676 F 12110 M 13516 F
  13614 F 14453 F 14542 M 14706 F 14798 F 15279 F 15532 M 15612 F
  15622 M 16207 F 16335 F 16338 M 16399 M 16633 F 16761 F 16769 F
  17364 M 17365 M 17369 M 17378 F 17455 F 17640 F 17676 M 17851 F
  17897 F 18023 M 10148 F 18181 F 10755 F 11859 F 16559 F 17571 F
  18442 F 18654 M 18722 M 18744 F 18844 M 19194 F 19575 F));

# Names where more of the words are given names, by hand.
my %NGIVEN = (qw(
  02992 2 12049 3 12854 2 13040 2 13387 3 14290 2 15477 2 15549 2
  15608 2 15622 2 16067 2 16217 2 16493 2 16614 2 16769 2 16811 2
  17163 2 17211 2 17390 2 17632 2 17716 2 18351 2 18353 2 08579 2
  18467 2 18518 2 18772 2 18978 3 18993 2 19084 2 19156 2 19274 2
  19333 2 19359 2 19528 2));
my $PART = qr/^(?:El|Al|De|Di|Da|Del|Van|Von|Le|La|Du)$/;

my @rows;
open my $fi, '<', $in or die;
while (<$fi>) { chomp; push @rows, [split /\|/, $_, -1] }
my %first_word;
$first_word{(split / /, $_->[2])[0]}++ for @rows;

# Given name -> gender votes from Greek surnames: -ς male, -α/-η female.
my %vote;
my $GREEK_PH = 'Ανεπίσημοι Βαθμοί Διάκρισης';
for my $r (@rows)
{
  next if $r->[1] eq $GREEK_PH;
  my @g = split / /, $r->[1];
  my $sur = plain($g[-1]);
  my $given = plain($g[0]);
  my $sx = $sur =~ /ς$/ ? 'M' : $sur =~ /[αη]$/ ? 'F' : '';
  $vote{$given}{$sx}++ if $sx;
}
# WBF genders by Latin given name, for the foreigners.
my %wvote;
{
  open my $fw, '<', $wbf or die; local $/ = '';
  while (my $b = <$fw>)
  {
    my ($n) = $b =~ /^NAME (\S+)/m or next;
    my ($g) = $b =~ /^GENDER ([MF])$/m or next;
    $wvote{plain($n)}{$g}++;
  }
}

# A middle word is a given name if it starts another name in the list,
# its Greek form is a given name (from the votes), or it is a WBF given
# name at least 3 times.
sub is_given
{
  my ($lat, $gr) = @_;
  return 0 if $lat =~ $PART;
  return 1 if $first_word{$lat};
  return 1 if $gr ne '' && $vote{plain($gr)};
  my $v = $wvote{plain($lat)} // {};
  return (($v->{M} // 0) + ($v->{F} // 0)) >= 3;
}

my (%n, @flag);
open my $fo, '>', $out or die;
for my $r (@rows)
{
  my ($id, $greek, $latin, $club, $level, $mp, $mpx, $mpp) = @$r;
  my ($first, $last);
  if ($FIX{$id}) { ($first, $last) = @{$FIX{$id}} }
  else
  {
    my @w = split ' ', $latin;
    if (@w == 2) { ($first, $last) = @w }
    else
    {
      # Given names: the first word, and following ones that start
      # some name in the list, while one word is left for the surname
      # (and a particle stays with it).
      my @gw = split ' ', $greek;
      my $k = 1;
      $k++ while $k < $#w && is_given($w[$k], @gw == @w ? $gw[$k] : '');
      $k = $NGIVEN{$id} if $NGIVEN{$id};
      $first = join ' ', @w[0 .. $k - 1];
      $last = join ' ', @w[$k .. $#w];
      push @flag, "SPLIT  $id | $latin -> $first | $last";
      $n{split3}++;
    }
  }

  # Gender.
  my ($gender, $why) = ('?', '');
  if ($greek ne $GREEK_PH && $greek =~ /\p{Greek}/)
  {
    my @g = split ' ', $greek;
    my $sur = plain($g[-1]);
    my $v = $vote{plain($g[0])} // {};
    my ($m, $f) = ($v->{M} // 0, $v->{F} // 0);
    if ($m + $f >= 5 && ($sur =~ /ς$/ ? $f : $m) >= 10 * (($sur =~ /ς$/ ? $m : $f) || 0.1))
      { ($gender, $why) = ($m > $f ? 'M' : 'F', "given name M=$m F=$f over surname") }
    elsif ($sur =~ /ς$/) { ($gender, $why) = ('M', 'surname -s') }
    elsif ($sur =~ /[αη]$/ && $sur !~ /^\p{Greek}+$/ ? 0 : $sur =~ /[αη]$/)
      { ($gender, $why) = ('F', 'surname -a/-i') }
    elsif ($m + $f && ($m == 0 || $f == 0 || $m >= 5 * $f || $f >= 5 * $m))
      { ($gender, $why) = ($m > $f ? 'M' : 'F', "given name M=$m F=$f") }
    elsif ($g[0] =~ /ς$/) { ($gender, $why) = ('M', 'given -s') }
    elsif (plain($g[0]) =~ /[αηω]$|ου$/) { ($gender, $why) = ('F', 'given -a/-i/-o') }
    # Surname says one thing, given name strongly the other: flag.
    if ($gender ne '?' && $why =~ /^surname/ && $m + $f >= 3)
    {
      my $other = $gender eq 'M' ? $f : $m;
      my $same = $gender eq 'M' ? $m : $f;
      push @flag, "CLASH  $id | $greek | $latin | $why, given M=$m F=$f"
        if $other > $same;
    }
  }
  if ($gender eq '?')
  {
    my $v = $wvote{plain((split / /, $first)[0])} // {};
    my ($m, $f) = ($v->{M} // 0, $v->{F} // 0);
    if ($m + $f && ($m >= 3 * $f || $f >= 3 * $m))
      { ($gender, $why) = ($m > $f ? 'M' : 'F', "WBF given M=$m F=$f") }
  }
  if ($MANUAL{$id}) { ($gender, $why) = ($MANUAL{$id}, 'by hand') }
  $n{"$gender"}++;
  (my $wk = $why) =~ s/ M=.*//; $n{"how: $wk"}++;
  push @flag, "GENDER $id | $greek | $latin | ? ($why)" if $gender eq '?';
  push @flag, "WBFGEN $id | $greek | $latin | $gender ($why)"
    if $why =~ /^WBF/;
  push @flag, "GIVEN  $id | $greek | $latin | $gender ($why)"
    if $why =~ /^given/;
  (my $mpn = $mp) =~ s/\.//g;
  print $fo join('|', $id, $first, $last, $gender, $greek, $club, $level,
    $mpn, $mpx, $mpp), "\n";
}
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print "$_ $n{$_}\n" for sort keys %n;
