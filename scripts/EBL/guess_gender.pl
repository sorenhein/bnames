#!perl
# Guess GENDER ? in wbf2.txt from given names, by country and overall,
# counted in wbf.txt and in the national lists with a gender column.
# Usage: guess_gender.pl wbf.txt wbf2.txt countries.txt natdir
#        [calib|list|apply|flag]
# flag: list wbf.txt genders the names disagree with (feed to pageev.pl).

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);

my ($wbf, $wbf2, $ctxt, $natdir, $mode) = @ARGV;
$mode //= 'list';

sub fold
{
  my $s = NFD(lc shift);
  $s =~ s/\p{Mn}//g;
  $s =~ tr/øłđı/oldi/;
  $s =~ s/ß/ss/g;
  $s =~ s/[^a-z]//g;
  return $s;
}

# Given-name keys of a WBF-style name (surname in capitals at the end):
# the whole given part joined, then each word.
sub given_wbf
{
  my ($name) = @_;
  my @nick = $name =~ /\(([^)]*)\)/g;
  $name =~ s/\([^)]*\)/ /g;
  my (@g, @s);
  my $in_surname = 0;
  for my $x (split ' ', $name)
  {
    $in_surname = 1 if $x =~ /[A-Z]{2}/ && $x !~ /[a-z]/;
    if ($in_surname) { push @s, $x; next }
    next if $x =~ /^(?:dr|mr|mrs|ms|prof|jr|sr)\.?$/i;
    push @g, grep { length > 1 } map { fold($_) } split /-/, $x;
  }
  push @g, map { fold($_) } map { split /[\s-]+/ } @nick;
  return (keys_of(@g), suffix_keys($s[-1] // q{}, $g[0] // q{}));
}

# Endings of the surname (last word) and of the first given name.
sub suffix_keys
{
  my ($sur, $giv) = @_;
  $sur = fold($sur);
  my @k;
  push @k, map { "S:" . substr($sur, -$_) } grep { length($sur) > $_ } (4, 3, 2)
    if $sur ne q{};
  push @k, map { "G:" . substr($giv, -$_) } grep { length($giv) > $_ } (3, 2)
    if $giv ne q{};
  return \@k;
}

sub keys_of
{
  my @g = grep { length > 1 } @_;
  return [] unless @g;
  my @k = (join(q{}, @g));
  push @k, @g if @g > 1;
  return \@k;
}

# ---- Countries: dir -> display ----
my %dir2country;
open my $cf, '<', $ctxt or die;
while (<$cf>)
{
  next if /^#/;
  my @f = split /,/;
  $dir2country{$f[1]} = $f[2] if $f[1] ne '';
}

# ---- Counts ----
my (%cnt, %own);          # $cnt{$country}{$key}{M|F}, '' = overall
sub add
{
  my ($country, $g, $sign, @keys) = @_;
  my %seen;
  for my $k (grep { ! $seen{$_}++ } @keys)
  {
    $cnt{$country}{$k}{$g} += $sign;
    $cnt{''}{$k}{$g} += $sign;
  }
}

my (@known, @unknown);     # wbf.txt players with M/F, for calibration
open my $wf, '<', $wbf or die;
{
  local $/ = '';
  while (my $b = <$wf>)
  {
    my ($n) = $b =~ /^NAME (.*)$/m or next;
    my ($c) = $b =~ /^COUNTRY (.*)$/m;
    my ($g) = $b =~ /^GENDER (\S+)$/m;
    my ($wn) = $b =~ /^WBF (\d+)$/m;
    if (defined $g && $g eq q{?} && defined $c) { push @unknown, [$n, $c, $wn] }
    next unless defined $g && $g =~ /^[MF]$/ && defined $c;
    my ($nk, $sk) = given_wbf($n);
    add($c, $g, 1, @$nk, @$sk);
    push @known, [$n, $c, $g, $nk, $sk, $wn];
  }
}
my $nwbf = @known;

my %G = (m => 'M', man => 'M', male => 'M', f => 'F', woman => 'F',
  female => 'F', femaly => 'F', 'ž' => 'F', z => 'F');
my $nnat = 0;
opendir my $dh, $natdir or die;
for my $d (sort readdir $dh)
{
  my $ff = "$natdir/$d/fields.txt";
  next unless -e $ff && -e "$natdir/$d/players.txt";
  my $country = $dir2country{$d} or next;
  open my $fh, '<', $ff or die;
  my @fields = grep { $_ ne '' && ! /:$/ } map { s/\s+$//r } <$fh>;
  close $fh;
  @fields = map { (split ' ', $_)[0] } @fields;
  my ($gi) = grep { lc $fields[$_] eq 'gender' } 0 .. $#fields;
  next unless defined $gi;
  my ($fi) = grep { lc $fields[$_] eq 'first' } 0 .. $#fields;
  my ($lfi) = grep { lc $fields[$_] eq q{last_first} } 0 .. $#fields;
  my ($li) = grep { lc $fields[$_] eq q{last} } 0 .. $#fields;
  next unless defined $fi || defined $lfi;
  open my $ph, '<', "$natdir/$d/players.txt" or die;
  while (my $l = <$ph>)
  {
    chomp $l;
    my @v = split /\|/, $l, -1;
    my $g = $G{lc($v[$gi] // '')} or next;
    my (@words, $sur);
    if (defined $fi)
    {
      @words = split /[\s-]+/, ($v[$fi] // q{});
      $sur = defined $li ? (split q{ }, ($v[$li] // q{}))[-1] : q{};
    }
    else { my @w = split q{ }, ($v[$lfi] // q{}); $sur = shift @w; @words = @w }
    my @f = grep { length > 1 } map { fold($_) } @words;
    my $nk = keys_of(@f);
    my $sk = suffix_keys($sur // q{}, $f[0] // q{});
    add($country, $g, 1, @$nk, @$sk);
    $nnat++;
  }
}

# ---- The rule ----
# Levels: this country, then overall.  At each level, the whole given
# name, then each word.  The first key with at least MIN players
# decides if one gender has RATIO times the other; otherwise ?.
my ($MIN, $RATIO) = ($ENV{GMIN} // 2, $ENV{GRATIO} // 10);
my ($SMIN, $SRATIO) = ($ENV{SMIN} // 20, $ENV{SRATIO} // 30);
my ($GMIN2, $GRATIO2) = ($ENV{GMIN2} // 50, $ENV{GRATIO2} // 50);

sub decide
{
  my ($c, $nk, $sk) = @_;
  my @k = @$nk;
  for my $lvl ($c, '')
  {
    for my $k (@k)
    {
      my $h = $cnt{$lvl}{$k} or next;
      my ($m, $f) = ($h->{M} // 0, $h->{F} // 0);
      next if $m + $f < $MIN;
      my $where = ($lvl eq '' ? 'overall' : 'country') .
        ($k eq $k[0] ? ', whole name' : ', one name');
      return ('M', $where, $m, $f) if $f * $RATIO <= $m;
      return ('F', $where, $m, $f) if $m * $RATIO <= $f;
      return ('?', "$where mixed", $m, $f);
    }
  }
  # Endings, in this country only: surname, then first given name.
  for my $type (qw(S G))
  {
    for my $k (grep { /^$type:/ } @$sk)
    {
      my $h = $cnt{$c}{$k} or next;
      my ($m, $f) = ($h->{M} // 0, $h->{F} // 0);
      my ($mn, $rt) = $type eq q{S} ? ($SMIN, $SRATIO) : ($GMIN2, $GRATIO2);
      next if $m + $f < $mn;
      my $where = ($type eq q{S} ? q{surname} : q{given name}) .
        " ending -" . substr($k, 2);
      return (q{M}, $where, $m, $f) if $f * $rt <= $m;
      return (q{F}, $where, $m, $f) if $m * $rt <= $f;
      last;
    }
  }
  return (q{?}, q{no data}, 0, 0);
}

if ($mode eq q{flag})
{
  my (@flag, @set);
  for my $p (@known)
  {
    my ($n, $c, $g, $nk, $sk, $wn) = @$p;
    add($c, $g, -1, @$nk, @$sk);
    my ($x, $why, $m, $f) = decide($c, $nk, $sk);
    add($c, $g, 1, @$nk, @$sk);
    next if $x eq q{?} || $x eq $g;
    my $support = $x eq q{M} ? $m : $f;
    push @flag, [$support, "$wn | GENDER $g, likely $x | $n | $c | $why M=$m F=$f"];
  }
  for my $p (@unknown)
  {
    my ($n, $c, $wn) = @$p;
    my ($nk, $sk) = given_wbf($n);
    my ($x, $why, $m, $f) = decide($c, $nk, $sk);
    next if $x eq q{?};
    push @set, "$wn | GENDER ?, likely $x | $n | $c | $why M=$m F=$f";
  }
  print join("\t", @$_), "\n" for sort { $b->[0] <=> $a->[0] } @flag;
  print "SET\t$_\n" for @set;
  exit;
}

if ($mode eq 'calib')
{
  my %t;
  for my $p (@known)
  {
    my ($n, $c, $g, $nk, $sk) = @$p;
    add($c, $g, -1, @$nk, @$sk);        # leave the player out
    my ($x, $why) = decide($c, $nk, $sk);
    add($c, $g, 1, @$nk, @$sk);
    $why =~ s/ mixed$//;
    $why =~ s/ ending .*/ ending/;
    $t{$why}{$x eq '?' ? '?' : ($x eq $g ? 'right' : 'WRONG')}++;
    print STDERR "WRONG $why: $n ($c) wbf.txt $g, guessed $x\n" if $x ne q{?} && $x ne $g && $why =~ /ending/;
  }
  print "Counted $nwbf wbf.txt players and $nnat national list entries\n";
  for my $w (sort keys %t)
  {
    print "$w: ", join('  ', map { "$_=$t{$w}{$_}" } sort keys %{$t{$w}}),
      "\n";
  }
  exit;
}

# ---- wbf2.txt ----
open my $f2, '<', $wbf2 or die;
my @blocks = do { local $/ = ''; <$f2> };
close $f2;
my (%n, @list);
for my $b (@blocks)
{
  next unless $b =~ /^GENDER \?$/m;
  my ($nm) = $b =~ /^NAME (.*)$/m;
  my ($c) = $b =~ /^COUNTRY (.*)$/m;
  my ($w) = $b =~ /^WBF (\d+)$/m;
  my ($g, $why, $m, $f) = decide($c, given_wbf($nm));
  $n{"$g ($why)" =~ s/ mixed\)$/, mixed)/r}++;
  push @list, "$g\t$w\t$nm\t$c\t$why M=$m F=$f";
  $b =~ s/^GENDER \?$/GENDER $g/m if $mode eq 'apply' && $g ne '?';
}
print "$n{$_} $_\n" for sort keys %n;
print "$_\n" for @list;
if ($mode eq 'apply')
{
  open my $o, '>', $wbf2 or die;
  print $o @blocks;
  close $o;
}
