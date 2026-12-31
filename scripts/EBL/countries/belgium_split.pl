# Belgium: split LAST_First into Last|First and guess Gender.
# Usage: perl belgium_split.pl players.txt wbf.txt out.txt flags.txt
# In:  ID|LAST_First|rating
# Out: ID|Last|First|Gender|rating|LAST_First
# Ratings with a decimal comma get a point.
# The surname is the words in capitals; a few rows are First LAST or
# all in capitals and are fixed by hand.
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($in, $wbf, $out, $flags) = @ARGV;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Names fixed by hand (ID => [Last, First]).
my %NAME;
# Genders by hand (ID => M/F).
my %MANUAL = (qw(
  10669 M 10768 M 10890 M 10984 M 11374 M 12308 M 12828 M 13367 M
  14449 M 21166 M 21598 M 21632 M 21716 M 21905 M 24848 M 26418 M
  27058 M 27059 M 27070 M 28213 M 29398 M 31201 M 33253 M 5174 M
  71213 M 71860 M 72158 M
  10470 F 12811 F 19177 F 22358 F 25794 F 27733 F 29704 F 30770 F
  25886 F 17912 F));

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

# LAST -> Last, word by word, also after ' and -: D'HONDT -> D'Hondt.
sub tc { my $s = lc shift; $s =~ s/(^|[\s'\-])(\w)/$1\u$2/g; $s }

my (@rows, @flag, %vote, %n);
open my $fi, '<', $in or die;
while (<$fi>)
{
  s/^\x{FEFF}//;
  chomp; s/\r$//;
  my ($id, $orig, $rating) = split /\|/, $_, -1;
  my ($last, $first);
  if ($NAME{$id}) { ($last, $first) = @{$NAME{$id}} }
  else
  {
    my @w = split ' ', $orig;
    # A surname word is all capitals; an accent may be in lower case
    # (CAMBRé).  The given names are the rest.
    my $cap = qr/^[\p{Lu}'\-]+\p{Ll}?$|^[\p{Lu}'\-]+\p{Ll}[\p{Lu}]+$/;
    my $k = 0;
    $k++ while $k < $#w && $w[$k] =~ $cap;
    if ($k == 0 && $w[-1] =~ $cap)
    {
      # First LAST.
      my $j = $#w;
      $j-- while $j > 1 && $w[$j - 1] =~ $cap;
      ($first, $last) = (join(' ', @w[0 .. $j - 1]),
        join(' ', @w[$j .. $#w]));
      push @flag, "SWAP   $id | $orig";
    }
    elsif ($k == 0)
    {
      # Last First in mixed case: one surname word, or Van Xxx.
      my $j = $w[0] =~ /^(?:van|de|le|la|du|von)$/i ? 2 : 1;
      ($last, $first) = (join(' ', @w[0 .. $j - 1]),
        join(' ', @w[$j .. $#w]));
      push @flag, "MIXED  $id | $orig";
    }
    else
    {
      ($last, $first) = (join(' ', @w[0 .. $k - 1]),
        join(' ', @w[$k .. $#w]));
    }
    $last = tc($last);
    # Given names all in capitals, or with a stray capital (CLaudine).
    if ($first =~ /^[\p{Lu}\s\-]{3,}$/ || $first =~ /^\p{Lu}{2}\p{Ll}/)
    {
      push @flag, "CASE   $id | $orig";
      $first = tc($first);
    }
  }
  $first =~ s/\.(?=\p{Lu})/. /g;   # J.G.M. -> J. G. M.
  $rating =~ s/,/./;                 # 230,5 -> 230.5
  push @rows, [$id, $last, $first, $rating, $orig];
}

for my $r (@rows)
{
  my ($id, $last, $first, $rating, $orig) = @$r;
  my $g0 = plain((split /[\s\-]/, $first)[0] // '');
  my $u = $wvote{$g0} // {};
  my ($m, $f) = ($u->{M} // 0, $u->{F} // 0);
  my ($gender, $why) = ('?', "WBF M=$m F=$f");
  if ($m + $f >= 1 && ($m >= 3 * $f || $f >= 3 * $m))
  {
    $gender = $m > $f ? 'M' : 'F';
    push @flag, "WEAK   $id | $first $last | $gender ($why)"
      if $m + $f < 3;
  }
  elsif ($first =~ /^\p{Lu}\.(\p{Lu}\.)*$/) { $why = 'initials' }
  ($gender, $why) = ($MANUAL{$id}, 'by hand') if $MANUAL{$id};
  push @flag, "GENDER $id | $first $last | ? ($why)" if $gender eq '?';
  $n{$gender}++;
  print {open_out()} join('|', $id, $last, $first, $gender, $rating,
    $orig), "\n";
}

my $fo;
sub open_out { $fo //= do { open my $h, '>', $out or die; $h } }
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print scalar(@rows), " players\n";
print "$_ $n{$_}\n" for sort keys %n;
