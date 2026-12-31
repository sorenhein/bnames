# Slovakia: tidy players.txt and list the birth years of the players who
# are in wbf.txt.
# Usage: perl slovakia_prep.pl players.txt wbf.txt out.txt wbf_years.txt
# In and out: rank|ID|last|first|club|MP_gold|MP_silver|MP_black|MP_bbo|
#   MP_sum|title|gender|category|ID2|year_birth|email|handle_bbo
# Gender Ž (žena) becomes F; st./ml. after the given name become Sr./Jr.
# after the surname; a given name '?' becomes empty.
# A list player is in wbf.txt by NBO SVK ID, else by name among the WBF
# players of Slovakia.
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($in, $wbf, $out, $years) = @ARGV;
die "usage\n" unless $years;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

my (%wnbo, %wname);
{
  open my $fw, '<', $wbf or die; local $/ = '';
  while (my $b = <$fw>)
  {
    my ($n) = $b =~ /^NAME (.+)$/m or next;
    $b =~ s/\n+$//;
    $wnbo{$1} = $b if $b =~ /^NBO SVK(\d+)$/m;
    push @{$wname{plain($n)}}, $b if $b =~ /^COUNTRY Slovakia$/m;
  }
}

my @wy;
open my $fi, '<', $in or die;
open my $fo, '>', $out or die;
while (<$fi>)
{
  chomp; s/\r$//;
  my @r = split /\|/, $_, -1;
  my ($id, $last, $first) = @r[1, 2, 3];
  if ($first =~ s/ st\.$//) { $last .= ' Sr.' }
  if ($first =~ s/ ml\.$//) { $last .= ' Jr.' }
  $first = '' if $first eq '?';
  ($last, $first) = ($first, $last) if $id == 394;   # Chrvala Benjamin
  @r[2, 3] = ($last, $first);
  $r[11] = 'F' if $r[11] eq 'Ž';
  print $fo join('|', @r), "\n";

  my $born = $r[14];
  my ($b, $how);
  (my $nm = "$first $last") =~ s/ (?:Sr|Jr)\.$//;
  if ($wnbo{$id}) { ($b, $how) = ($wnbo{$id}, "NBO SVK$id") }
  elsif ($first ne '' && $wname{plain($nm)} && @{$wname{plain($nm)}} == 1)
    { ($b, $how) = ($wname{plain($nm)}[0], 'name') }
  next unless $b;
  my ($w) = $b =~ /^WBF (\d+)$/m;
  my ($wn) = $b =~ /^NAME (.+)$/m;
  # Not the same surname: the NBO number is wrong, so no year.
  (my $ls = $last) =~ s/ (?:Sr|Jr)\.$//;
  if (index(plain($wn), plain((split ' ', $ls)[-1])) < 0)
  {
    push @wy, [$w, "WBF $w | $wn | ID $id $first $last | by $how | " .
      "names differ, no year\n"];
    next;
  }
  my ($has) = $b =~ /^BIRTH_EXACT (\d+)$/m;
  my $note = !$born ? 'no year in the list'
    : !$has ? "add BIRTH_EXACT $born"
    : $has == $born ? 'already there' : "wbf.txt has $has, list $born";
  push @wy, [$w, "WBF $w | $wn | ID $id $first $last | by $how | $note\n"];
}
open my $fy, '>', $years or die;
print $fy $_->[1] for sort { $a->[0] <=> $b->[0] } @wy;
print scalar(@wy), " in wbf.txt\n";
