# Romania: split LAST_FIRST into Last|First and guess Gender.
# Usage: perl romania_split.pl players.txt wbf.txt out.txt flags.txt
# In:  rank|LAST_FIRST|ID|rating|MP_year|MP_prev
# Out: rank|Last|First|ID|rating|Gender|MP_year|MP_prev
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($in, $wbf, $out, $flags) = @ARGV;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Surnames of more than one word, by hand (ID => number of words).
my %NSUR = (qw(1345 2));
# Rows given as FIRST LAST, by hand.
my %SWAP = map { $_ => 1 } qw(2814);
# Genders by hand (ID => M/F).
my %MANUAL = (qw(
  2685 F 2715 F 2717 F 49 F 2722 F 1447 M 2511 M 8183 M
  152 F 138 F 2849 F 2695 F 2519 F 957 F 2718 F 362 M));
# Romanian given names in -a that are male.
my %MALE_A = map { $_ => 1 } qw(mircea horia luca toma sava costea
  ilea mila nicola georgica horea mihaita mihnea nedelea petrica
  stefanita);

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

sub tc
{
  my $w = lc shift;
  $w =~ s/(^|[-'])(\p{L})/$1\u$2/g;
  return $w;
}

my (%n, @flag);
open my $fi, '<', $in or die;
open my $fo, '>', $out or die;
while (<$fi>)
{
  chomp;
  my ($rank, $name, $id, $rating, $mpy, $mpp) = split /\|/, $_, -1;
  my @w = split ' ', $name;
  @w = reverse @w if $SWAP{$id};
  my $k = $NSUR{$id} // 1;
  my $last = join ' ', map { tc($_) } @w[0 .. $k - 1];
  my $first = join ' ', map { tc($_) } @w[$k .. $#w];

  my $g0 = plain((split /[- ]/, $first)[0]);
  my $v = $wvote{$g0} // {};
  my ($m, $f) = ($v->{M} // 0, $v->{F} // 0);
  my ($gender, $why) = ('?', '');
  if ($m + $f >= 2 && ($m >= 3 * $f || $f >= 3 * $m))
    { ($gender, $why) = ($m > $f ? 'M' : 'F', "WBF M=$m F=$f") }
  elsif ($g0 =~ /a$/) { ($gender, $why) = $MALE_A{$g0} ?
    ('M', 'male -a') : ('F', 'ends in -a') }
  elsif ($g0 =~ /[bcdfghjklmnpqrstvwxzuie]$/)
    { ($gender, $why) = ('M', 'ends not in -a') }
  $gender = $MANUAL{$id}, $why = 'by hand' if $MANUAL{$id};
  $n{$gender}++;
  push @flag, "GENDER $id | $name | $gender ($why)"
    if $why !~ /^(WBF|by hand)/;
  push @flag, "WORDS  $id | $name -> $last | $first" if @w > 2;
  print $fo join('|', $rank, $last, $first, $id, $rating, $gender,
    $mpy, $mpp), "\n";
}
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print "$_ $n{$_}\n" for sort keys %n;
