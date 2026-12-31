# Czech Republic: add and guess Gender; list the birth years of the
# players who are in wbf.txt.
# Usage: perl czech_split.pl players.txt wbf.txt out.txt flags.txt
#          wbf_years.txt
# In:  rank|ID|last|first|club_ID|member_type|year_birth|category|
#      MP_sum|title
# Out: rank|ID|Last|First|Gender|club_ID|member_type|year_birth|
#      category|MP_sum|title
# Gender: a W in the category (women), a surname in -á (Nováková),
# WBF votes on the given name, by hand.
# A list player is in wbf.txt by NBO CZE ID, else by name among the
# WBF players of the Czech Republic.
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($in, $wbf, $out, $flags, $years) = @ARGV;
die "usage\n" unless $years;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Genders by hand (ID => M/F).
my %MANUAL = (qw(1436 M 2185 M 3348 M 3811 M 3613 M));

my (%wvote, %wnbo, %wname);
{
  open my $fw, '<', $wbf or die; local $/ = '';
  while (my $b = <$fw>)
  {
    my ($n) = $b =~ /^NAME (.+)$/m or next;
    my ($g) = $b =~ /^GENDER ([MF])$/m;
    $wvote{plain((split ' ', $n)[0])}{$g}++ if $g;
    $b =~ s/\n+$//;
    $wnbo{$1} = $b if $b =~ /^NBO CZE(\d+)$/m;
    push @{$wname{plain($n)}}, $b if $b =~ /^COUNTRY Czech Republic$/m;
  }
}

my (@flag, %n, @wy);
open my $fi, '<', $in or die;
open my $fo, '>', $out or die;
while (<$fi>)
{
  chomp; s/\r$//;
  my ($rank, $id, $last, $first, @rest) = split /\|/, $_, -1;
  my ($club, $type, $born, $cat, $mp, $title) = @rest;
  $rest[4] = $mp = "0" if $mp eq "";   # no points
  my $g0 = plain((split /[\s\-]/, $first)[0] // '');
  my $u = $wvote{$g0} // {};
  my ($m, $f) = ($u->{M} // 0, $u->{F} // 0);
  my ($gender, $why) = ('?', "WBF M=$m F=$f");
  if ($cat =~ /W/) { ($gender, $why) = ('F', 'category W') }
  elsif ($last =~ /á$/) { ($gender, $why) = ('F', 'surname -á') }
  elsif ($m + $f >= 1 && ($m >= 3 * $f || $f >= 3 * $m))
    { ($gender, $why) = ($m > $f ? 'M' : 'F', "WBF M=$m F=$f") }
  ($gender, $why) = ($MANUAL{$id}, 'by hand') if $MANUAL{$id};
  # A woman by her given name but not by category or surname, or the
  # other way round, is worth a look.
  push @flag, "CHECK  $id | $first $last | $cat | $gender ($why; " .
    "WBF M=$m F=$f)"
    if ($gender eq 'F' && $m > 3 * $f) || ($gender eq 'M' && $f > 3 * $m)
      || ($gender eq 'M' && $first =~ /a$/);
  push @flag, "GENDER $id | $first $last | ? ($why)" if $gender eq '?';
  $n{$gender}++;
  print $fo join('|', $rank, $id, $last, $first, $gender, @rest), "\n";

  # The WBF player, for the birth year.
  my ($b, $how);
  if ($wnbo{$id}) { ($b, $how) = ($wnbo{$id}, "NBO CZE$id") }
  elsif ($wname{plain("$first $last")} &&
      @{$wname{plain("$first $last")}} == 1)
    { ($b, $how) = ($wname{plain("$first $last")}[0], 'name') }
  next unless $b;
  my ($w) = $b =~ /^WBF (\d+)$/m;
  my ($wn) = $b =~ /^NAME (.+)$/m;
  my ($has) = $b =~ /^BIRTH_EXACT (\d+)$/m;
  my $note = !$born ? 'no year in the list'
    : !$has ? "add BIRTH_EXACT $born"
    : $has == $born ? 'already there' : "wbf.txt has $has, list $born";
  push @wy, [$w, "WBF $w | $wn | ID $id $first $last | by $how | $note\n"];
}
open my $fy, '>', $years or die;
print $fy $_->[1] for sort { $a->[0] <=> $b->[0] } @wy;
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print scalar(@wy), " in wbf.txt\n";
print "$_ $n{$_}\n" for sort keys %n;
