# Slovenia: put back the html pages that are missing from players.txt,
# add and guess Gender.
# Usage: perl slovenia_split.pl players.txt wbf.txt out.txt flags.txt
#          page1.html.gz ... page11.html.gz
# In:  ID|last|first|club|rating|category|status|active_flag
# Out: ID|Last|First|Gender|club|rating|category|status|active_flag
# A player whose ID is not in players.txt is taken from the html pages,
# in page order; a repeated line is kept once. Rating 1,5 becomes 1.5.
# Gender: the Slovene WBF player of the same name, by hand, given names
# in -a are women (but Luka, Jaka...), the rest men (but Ingrid, Nives...),
# checked against WBF votes.
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($in, $wbf, $out, $flags, @pages) = @ARGV;
die "usage\n" unless @pages;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Genders by hand (ID => M/F).
my %MANUAL = ();

# Men in -a, women not in -a (plain, lower case).
my %MALE_A = map { $_ => 1 } qw(luka jaka matija nikola andrija toma mitja
  sasa ilija kosta mirza);
my %FEMALE = map { $_ => 1 } qw(renate ingrid elfi karen lynda judit
  waltraud brigitte astrid sabine beatrix mirjam anni ines ruth nives
  karmen mili niky edith gudrun heidi helen ellen doris carmen
  marija-minka lija-ana lidija-ana elisabeth margit gizela erzsebet);

my (%wvote, %wname);
{
  open my $fw, '<', $wbf or die; local $/ = '';
  while (my $b = <$fw>)
  {
    my ($n) = $b =~ /^NAME (.+)$/m or next;
    my ($g) = $b =~ /^GENDER ([MF])$/m or next;
    $wvote{plain((split /[\s\-]/, $n)[0])}{$g}++;
    push @{$wname{plain($n)}}, $g
      if $b =~ /^COUNTRY(?:_DEPRECATED)? Slovenia$/m;
  }
}

# The players of players.txt, then those only in the html pages.
my (@rows, %have, $dup);
open my $fi, '<', $in or die;
while (<$fi>)
{
  chomp; s/\r$//;
  my @r = split /\|/, $_, -1;
  push @r, '' while @r < 8;
  if ($have{$r[0]}++) { $dup++; next }
  push @rows, \@r;
}
my $added = 0;
for my $p (@pages)
{
  open my $fh, '-|', 'gzip', '-dc', $p or die;
  my $t = do { local $/; <$fh> };
  for my $tr ($t =~ /<tr.*?<\/tr>/gs)
  {
    my @c = map { (my $x = $_) =~ s/<[^>]+>//g; $x =~ s/^\s+|\s+$//g; $x }
      $tr =~ /<td.*?<\/td>/gs;
    next unless @c > 8 && $c[1] =~ /^\d+$/ && $c[2] !~ /^\d*$/;
    next if $have{$c[1]}++;
    push @rows, [@c[1 .. 8]];
    $added++;
  }
}

my (@flag, %n);
open my $fo, '>', $out or die;
for my $r (@rows)
{
  my ($id, $last, $first, $club, $rating, @rest) = @$r;
  $rating =~ tr/,/./;
  # Dr. in front of the given name; Mag. dropped; stray marks.
  $first = "Dr. $first" if $last =~ s/^Dr\.\s+//;
  $first =~ s/^dr\.\s/Dr. /;
  $last =~ s/^Mag\.\s+//;
  $last =~ s/,$//;
  $first .= " $1" if $last =~ s/^(\p{Lu}\.)\s+//;   # S. Paradiz
  $first .= '.' if $first =~ /^\p{Lu}$/;              # P Vedlin
  (my $given = $first) =~ s/^dr\.\s*//i;
  $given =~ s/^\p{Lu}\.$//;
  my $g0 = plain((split /[\s\-]/, $given)[0] // '');
  my $u = $wvote{$g0} // {};
  my ($m, $f) = ($u->{M} // 0, $u->{F} // 0);
  my $wp = $wname{plain("$given $last")};
  my ($gender, $why) = ('?', '');
  if ($MANUAL{$id}) { ($gender, $why) = ($MANUAL{$id}, 'by hand') }
  elsif ($wp && !grep { $_ ne $wp->[0] } @$wp)
    { ($gender, $why) = ($wp->[0], 'Slovene WBF player') }
  elsif ($g0 eq '' || $g0 =~ /^\w$/) { $why = 'no given name' }
  elsif ($FEMALE{plain($given)} || $FEMALE{$g0}) { ($gender, $why) = ('F', 'name list') }
  elsif ($MALE_A{$g0}) { ($gender, $why) = ('M', 'name list') }
  elsif ($g0 =~ /a$/) { ($gender, $why) = ('F', 'ends in -a') }
  else { ($gender, $why) = ('M', 'does not end in -a') }
  push @flag, "GENDER $id | $first $last | ? ($why)" if $gender eq '?';
  push @flag, "CHECK  $id | $first $last | $gender ($why; WBF M=$m F=$f)"
    if $why =~ /-a/ && (($gender eq 'F' && $m > $f) ||
      ($gender eq 'M' && $f > $m));
  $n{$gender}++;
  print $fo join('|', $id, $last, $first, $gender, $club, $rating, @rest),
    "\n";
}
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print "$dup repeated lines dropped, $added players added from the pages\n";
print "$_ $n{$_}\n" for sort keys %n;
