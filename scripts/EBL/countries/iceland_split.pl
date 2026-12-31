# Iceland: read the saved pages of the Icelandic master-point list
# (web/iceland1.html ... iceland17.html), split each name into
# First|Last, guess Gender and summarize each player's point history
# as a range of years.
# Usage: perl iceland_split.pl wbf.txt old_players.txt out.txt
#          flags.txt page.html...
# old_players.txt is the earlier list (rank|First|Last|Gender|...),
# whose genders were partly set by hand; it is only used for genders.
# Out: ID|rank|First|Last|Gender|club|bronze|silver|gold|sum|years|
#      legacy|name
# ID is the site's data-id.  # and Röð are the same rank.  years is
# the first and last year of a point entry, leaving out the transfer
# from the older system (Fært úr eldra kerfi, July 2017); legacy says
# whether there is such a transfer.
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($wbf, $old, $out, $flags, @pages) = @ARGV;
die "usage\n" unless @pages;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Name fixes by hand (rank => name), for names that run together or
# have typos.
my %RNAME = (
  512 => 'Guðmundur Friðgeir Magnússon',
  1129 => 'Þorsteinn Þorgeirsson',
  1373 => 'Magnús B. Jónsson',
  1683 => 'Júlíana Þ. Lárusdóttir',
  2139 => 'Richard Þorgeirsson',
  2602 => 'Magnús Þorgeirsson',
  2636 => 'Sigurður Skúlason',
  3098 => 'Guttormur Þorsteinsson',
);
# Genders by hand (rank => M/F), where nothing else decides.
my %MANUAL = (qw(1238 M 1366 M 3042 M));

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

# Genders of the earlier list, by whole name and by given name.
my (%oldg, %ovote);
{
  open my $fo, '<', $old or die;
  while (<$fo>)
  {
    chomp;
    my @r = split /\|/;
    my ($first, $last, $g) = @r[1, 2, 3];
    next unless $g && $g =~ /^[MF]$/;
    $last =~ s/ (?:Jr|Sr)\.$//;
    $oldg{plain("$first $last")}{$g}++;
    $ovote{plain((split ' ', $first)[0])}{$g}++;
  }
}

my (@rows, %vote, %n, @flag);
for my $page (@pages)
{
  open my $fp, '<', $page or die "$page: $!";
  local $/; my $s = <$fp>;
  my $re = qr{<tr class="tr-data"[^>]*data-id="(\d+)">(.*?)</tr>\s*}s;
  while ($s =~ m{$re<tr class="tr-points bp-points-\1">(.*?)</div>}gs)
  {
    my ($id, $main, $det) = ($1, $2, $3);
    my @c = map { s/<[^>]+>//gr =~ s/^\s+|\s+$//gr }
      $main =~ m{<td[^>]*>(.*?)</td>}gs;
    die "$page $id: " . scalar(@c) . " columns\n" unless @c == 8;
    my ($rank, $rank2, $orig, $club, $br, $si, $go, $sum) = @c;
    push @flag, "RANK   $id | # $rank but Röð $rank2" if $rank ne $rank2;
    for ($orig, $club) { s/&amp;/&/g; s/&#0?39;/'/g }
    my ($legacy, @years) = ('no');
    while ($det =~ m{<td>([^<]*)</td>\s*<td>\w{3} \d+, (\d{4}) }g)
    {
      if ($1 eq 'Fært úr eldra kerfi') { $legacy = 'yes' }
      else { push @years, $2 }
    }
    @years = sort @years;
    my $years = @years ? "$years[0]-$years[-1]" : '';

    my $name = $RNAME{$rank} // $orig;
    # Words that tell namesakes apart: the young and the old.
    my $dynast = '';
    $dynast = ' Jr.' if $name =~ s/,? (?:Jr\.|ungi)$//;
    $dynast = ' Sr.' if $name =~ s/,? (?:Sr\.|gamli)$//;
    # Places and stray marks.
    $name =~ s/, (?:Snæfellsnes|Hvanneyri|Hólmavík|Rang)$//;
    $name =~ s/ (?:-1|Rvik)$//;
    $name =~ s/-(?:GSE)?$//;
    $name =~ s/,$//;
    $name =~ s/ G\.D\. / G. D. /;
    $name =~ s/(\p{Lu}\.)(\p{Lu})/$1 $2/g;   # R.Guðmundsdóttir
    $name =~ s/ (\p{Lu}),/ $1./g;            # Þ, Hafsteinss
    my @w = split ' ', $name;
    $_ = ucfirst for @w;
    # Middle words: J -> J., and abbreviations (St., Kr.) -> initials,
    # which names reads.  name keeps them whole.
    for my $i (1 .. $#w - 1)
    {
      $w[$i] .= '.' if $w[$i] =~ /^\p{Lu}$/;
      $w[$i] = "$1." if $w[$i] =~ /^(\p{Lu})\p{Ll}+\.$/;
    }
    # Patronymics cut short: Eggertsd. and Skarphéðinss.
    if (@w > 1)
    {
      $w[-1] =~ s/sd\.$|sdótti$/sdóttir/;
      $w[-1] =~ s/ss\.?$/sson/;
    }
    $name = join ' ', @w;
    push @flag, "FIXED  $rank | $orig -> $name$dynast"
      if "$name$dynast" ne $orig;
    push @rows, [$id, $rank, $name, $dynast, $club, $br, $si, $go, $sum,
      $years, $legacy, $orig];
    next if @w < 2;
    my $sur = plain($w[-1]);
    my $sx = $sur =~ /son$/ ? 'M' : $sur =~ /dott[ií]r$/ ? 'F' : '';
    $vote{plain($w[0])}{$sx}++ if $sx;
  }
}

sub decide
{
  my ($v) = @_;
  my ($m, $f) = ($v->{M} // 0, $v->{F} // 0);
  return () unless $m + $f && ($m >= 3 * $f || $f >= 3 * $m);
  return ($m > $f ? 'M' : 'F', "M=$m F=$f");
}

open my $fo, '>', $out or die;
for my $row (@rows)
{
  my ($id, $rank, $name, $dynast, @r) = @$row;
  my @w = split ' ', $name;
  my ($first, $last) = @w > 1 ? (join(' ', @w[0 .. $#w - 1]), $w[-1])
    : ($w[0], '');
  push @flag, "ONE    $rank | $name" if @w < 2;

  my $sur = plain($last);
  my $g0 = plain($w[0]);
  my ($gender, $why) = ('?', '');
  my @d;
  if ($sur =~ /son$/) { ($gender, $why) = ('M', '-son') }
  elsif ($sur =~ /dott[ií]r$/) { ($gender, $why) = ('F', '-dottir') }
  elsif (@d = decide($oldg{plain($name)} // {}))
    { ($gender, $why) = ($d[0], "old list") }
  elsif (@d = decide($vote{$g0} // {}))
    { ($gender, $why) = ($d[0], "list $d[1]") }
  elsif (@d = decide($ovote{$g0} // {}))
    { ($gender, $why) = ($d[0], "old list given $d[1]") }
  else
  {
    my $u = $wvote{$g0} // {};
    my ($wm, $wf) = ($u->{M} // 0, $u->{F} // 0);
    ($gender, $why) = ($wm > $wf ? 'M' : 'F', "WBF M=$wm F=$wf")
      if $wm + $wf >= 2 && ($wm >= 3 * $wf || $wf >= 3 * $wm);
  }
  ($gender, $why) = ($MANUAL{$rank}, 'by hand') if $MANUAL{$rank};
  push @flag, "GENDER $rank | $name | $gender ($why)"
    unless $why =~ /^-/;
  $n{$gender}++;
  print $fo join('|', $id, $rank, $first, $last . $dynast, $gender, @r),
    "\n";
}
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print scalar(@rows), " players\n";
print "$_ $n{$_}\n" for sort keys %n;
