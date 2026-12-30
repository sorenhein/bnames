#!/usr/bin/perl
# The teams of each wbf.txt block from the WBF player pages: the rows
# of "Playing Record (Team Events)" on the pages of its WBF and
# WBF_DEPRECATED numbers, without the rows in tournament_exceptions.txt.
# "pc of team X" (playing captain) counts as playing for X.
#
# A tournament is national if most of its team names are countries
# (countries.txt and team_countries.txt) and neither its name nor its
# category says transnational.  A youth tournament (Juniors, or Youth
# in the name) that is not national but has some country teams is
# mixed.  The rest are other.  team_tournaments.txt overrides this.
#
# In a national tournament every team is a cap: a country, each
# country of a joint team (SWEDEN-ICELAND), the country a name starts
# with (CHINA SMEG), or else the most common COUNTRY of the team's
# players in wbf.txt (ACES, DEFENDING CHAMPIONS, zonal teams).  In a
# mixed tournament only the countries and joint teams are caps.  A cap
# for another country than the player's own is still a cap.  The caps
# go by the category of the tournament:
#
#   JUNIORS  Junior, Schools, Under-16 to Under-31 (also Under-26
#            Women), University, Youngsters, Youth
#   SENIORS, WOMEN, MIXED, and OPEN for the rest
#
# All other teams are team names, without "pc of team", numbers, age
# and gender words and colours at the end; names that are the same
# apart from case, accents and punctuation are combined.
#
#   WBF_CAPS_OPEN Denmark (9)
#   WBF_CAPS_JUNIORS Denmark (3)
#   WBF_TEAMS Winners (9), Fun Team (3), Losers (1)
#
# Most tournaments first; a new line where one would pass 72 columns.
#
# Usage: perl wbf_teams.pl wbf.txt out.txt flags.txt pagedir [pagedir ...]
#        MERGE=1 perl wbf_teams.pl ...
#
# out.txt has a block for each wbf.txt block with teams; flags.txt
# has the statistics and the cases to look at.  Keep it in ~/data/EBL
# (wbf_teams_flags.txt), not here.
#
# With MERGE=1, out.txt is instead wbf.txt with the WBF_CAPS_* and
# WBF_TEAMS lines in each block with teams, in place of the old ones
# (at the end if there are none).  Old WBF_CAPS_* and WBF_TEAMS lines
# are removed if the pages have no teams.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));
use Encode qw(decode);
use FindBin;
use Unicode::Normalize qw(NFD);

my ($wbf_file, $out_file, $flag_file, @pagedirs) = @ARGV;
die "Usage: wbf_teams.pl wbf.txt out.txt flags.txt pagedir [pagedir ...]\n"
  unless @pagedirs;
my $MERGE = $ENV{MERGE} // 0;
my $COUNTRIES = "$FindBin::Bin/../../src/resources/countries.txt";
my $WIDTH = 72;
my $SHARE = 0.75;      # Country teams needed for a national tournament

my @CATS = qw(OPEN JUNIORS SENIORS WOMEN MIXED);

# Case, accents and punctuation do not matter; dots go (U.S.A.).
sub fold
{
  my $s = NFD(shift);
  $s =~ s/\p{Mn}//g;
  $s = lc $s;
  $s =~ s/\.//g;
  $s =~ s/&/ and /g;
  $s =~ s/[^a-z0-9]+/ /g;
  $s =~ s/^ | $//g;
  return $s;
}

# Age and gender words, also glued to numbers (U26W).
my $AGE = qr/juniors?|girls|boys|young|youngsters?|youth|schools?|kids|
  university|universities|students?|u\d\d[wg]?|under\s?\d\d[wg]?|seniors?|
  women|womens|ladies|men|mens|mixed|open/x;
my $PARTICLE = qr/de|di|da|del|der|den|du|van|von|la|le|el|al/i;
my $COLOUR = qr/blue|red|white|green|black|gold|orange|yellow/;

# The name without numbers (also glued on, as in USA1, but not U26),
# age and gender words and colours at the end (DENMARK WHITE); for a
# team name.  A name that is nothing else (SENIOR, 777) is kept.
sub strip_name
{
  my ($t) = @_;
  $t =~ s/^\s*n?pc of team\s+//i;
  my $orig = $t =~ s/^\s+|\s+$//gr;
  $t =~ s/(?<=[A-Za-z]{2})(?=\d)/ /g;
  $t =~ s/(?<=\d)(?=[A-Za-z]{2})/ /g;
  my @w = grep { my $f = fold($_); $f ne '' && $f !~ /^(?:$AGE)$/ &&
    $f !~ /^\d+$/ } split /\s+/, $t;
  pop @w while @w && $w[-1] =~ /^(?:I{1,3}|IV)$/;
  pop @w while @w > 1 && fold($w[-1]) =~ /^(?:$COLOUR)$/ &&
    ! (@w == 2 && fold($w[0]) eq 'team');
  my $s = join ' ', @w;
  $s =~ s/[(),]//g;
  $s =~ s/\s+/ /g;
  $s =~ s/^ | $//g;
  return $s ne '' ? $s : $orig =~ s/[(),]//gr;
}

# ---- Countries ----
my %C;
{
  open my $fh, '<', $COUNTRIES or die "Cannot read $COUNTRIES\n";
  while (<$fh>)
  {
    next if /^#/;
    chomp;
    my @f = split /,/, $_, -1;
    for my $x ($f[0], $f[2], $f[3], split(/\|/, $f[4] // ''),
      split(/\|/, $f[5] // ''))
    {
      $C{fold($x)} //= $f[2] if defined $x && $x ne '';
    }
  }
  my $file = "$FindBin::Bin/team_countries.txt";
  open $fh, '<', $file or die "Cannot read $file\n";
  while (my $l = <$fh>)
  {
    next if $l =~ /^\s*(?:#|$)/;
    chomp $l;
    my ($t, $c) = map { s/^\s+|\s+$//gr } split /\|/, $l;
    die "$file, line $.: expected team name|country\n"
      unless defined $c && $c ne '';
    $C{fold($t)} = $c;
  }
}

# The country, ZONE, or JOINT (two countries, as in SWEDEN-ICELAND)
# of a team name, or undef; for the kind of tournament.
sub country_key
{
  my $s = fold(shift);
  $s =~ s/\b(?:$COLOUR|team|national)\b//g;
  $s =~ s/\s+[a-d]$//;
  $s =~ s/\s+/ /g;
  $s =~ s/^ | $//g;
  return $s;
}

sub country_of
{
  my $name = strip_name(shift);
  my $c = $C{country_key($name)};
  return $c if $c;
  my @p = joint_parts($name);
  return 'JOINT' if @p == 2 && $C{country_key($p[0])} &&
    $C{country_key($p[1])};
  return undef;
}

# The two parts of a possible joint team: split at / or -, or two codes
# of three letters (ARG URU).
sub joint_parts
{
  my ($name) = @_;
  my @p = split m{\s*[/-]\s*}, $name;
  @p = split / /, $name if @p == 1 && $name =~ /^[A-Za-z]{3} [A-Za-z]{3}$/;
  return @p;
}

# The countries a team name stands for: one, two for a joint team, or
# none (also for a zone).
sub countries_of
{
  my $name = strip_name(shift);
  my $c = $C{country_key($name)};
  return $c eq 'ZONE' ? () : ($c) if $c;
  my @p = map { $C{country_key($_)} } joint_parts($name);
  return @p if @p == 2 && ! grep { ! $_ || $_ eq 'ZONE' } @p;
  return ();
}

# The country a team name starts with (CHINA SMEG), or undef.
sub prefix_country
{
  my @w = split / /, strip_name(shift);
  for my $n (reverse 1 .. (@w < 4 ? @w - 1 : 3))
  {
    my $c = $C{country_key(join ' ', @w[0 .. $n - 1])};
    return $c if $c && $c ne 'ZONE';
  }
  return undef;
}

# ---- Overrides and exceptions ----
my %KIND;
{
  my $file = "$FindBin::Bin/team_tournaments.txt";
  open my $fh, '<', $file or die "Cannot read $file\n";
  while (my $l = <$fh>)
  {
    next if $l =~ /^\s*(?:#|$)/;
    my ($t, $k) = map { s/^\s+|\s+$//gr } (split /\|/, $l)[0, 1];
    die "$file, line $.: expected tournament|national, mixed or " .
      "other|why\n" unless defined $k && $t =~ /^\d+$/ &&
        $k =~ /^(?:national|mixed|other)$/;
    $KIND{$t} = $k;
  }
}

my %EXCEPT;
{
  my $file = "$FindBin::Bin/tournament_exceptions.txt";
  open my $fh, '<', $file or die "Cannot read $file\n";
  while (my $l = <$fh>)
  {
    next if $l =~ /^\s*(?:#|$)/;
    my ($p, $t, $y) = map { defined ? s/^\s+|\s+$//gr : undef }
      (split /\|/, $l)[0 .. 2];
    $EXCEPT{"$p|$t|$y"} = 0;
  }
}

# ---- The team rows of the pages ----
sub clean
{
  my ($s) = @_;
  $s =~ s/<[^>]*>//g;
  $s =~ s/&nbsp;/ /g;
  $s =~ s/&amp;/&/g;
  $s =~ s/\s+/ /g;
  $s =~ s/^ | $//g;
  return $s;
}

# [tournament key, year, title, event, team, category line]
sub page_rows
{
  my ($pno) = @_;
  my ($file) = grep { -e } map { "$_/$pno.html" } @pagedirs;
  return () unless $file;
  open my $fh, '<:raw', $file or die;
  my $c = decode('iso-8859-1', do { local $/; <$fh> });
  close $fh;
  my ($sec) = $c =~
    /Playing Record \(Team Events\)(.*?)(?:table-titlerow|<\/form>)/s
    or return ();
  my @rows;
  for my $tr ($sec =~ /<tr>(.*?)<\/tr>/sg)
  {
    my @td = $tr =~ /<td[^>]*>(.*?)<\/td>/sg;
    next unless @td >= 4;
    my ($year) = $td[0] =~ /(\d{4})/ or next;
    my ($id) = $td[1] =~ /qtournid=(\d+)/;
    my @ev = map { clean($_) } split /<br\s*\/?>/i, $td[1];
    my @tm = map { clean($_) } split /<br\s*\/?>/i, $td[3];
    my $k = "$pno|" . ($id // '-') . "|$year";
    if (exists $EXCEPT{$k}) { $EXCEPT{$k}++; next }
    push @rows, [($id // "-$year $ev[0] - " . ($ev[1] // '')), $year,
      $ev[0] // '',
      $ev[1] // '', $tm[0] // '', $tm[1] // ''];
  }
  return @rows;
}

my (@blocks, %rows, %country_of_block);
{
  open my $in, '<', $wbf_file or die "Cannot read $wbf_file\n";
  local $/ = '';
  while (my $b = <$in>)
  {
    my ($w) = $b =~ /^WBF (\d+)$/m or next;
    my ($name) = $b =~ /^NAME (.*)$/m;
    my @ctry = $b =~ /^COUNTRY(?:_DEPRECATED)? (.*)$/mg;
    push @blocks, [$w, $name];
    $country_of_block{$w} = \@ctry;
    my %seen;
    for my $pno ($w, $b =~ /^WBF_DEPRECATED (\d+)$/mg)
    {
      for my $r (page_rows($pno))
      {
        next if $seen{"$r->[0]|$r->[4]"}++;
        push @{$rows{$w}}, $r;
      }
    }
  }
}

# ---- The tournaments ----
my (%T, %catvote);
for my $w (keys %rows)
{
  for my $r (@{$rows{$w}})
  {
    my $t = $T{$r->[0]} //= { title => "$r->[1] $r->[2] - $r->[3]",
      name => $r->[2], teams => {} };
    $t->{teams}{$r->[4]}++;
    $catvote{$r->[0]}{$r->[5]}++ if $r->[5] ne '';
  }
}

sub category
{
  my ($text) = @_;
  return 'JUNIORS' if $text =~ /Junior|Schools|Under-\d|University|
    Youngster|Youth|Girls|\bU\d\d/xi;
  return 'SENIORS' if $text =~ /Senior/i;
  return 'WOMEN' if $text =~ /Women|Ladies/i;
  return 'MIXED' if $text =~ /Mixed/i;
  return 'OPEN';
}

for my $k (keys %T)
{
  my $t = $T{$k};
  my @line = sort { $catvote{$k}{$b} <=> $catvote{$k}{$a} }
    keys %{$catvote{$k} // {}};
  $t->{catline} = $line[0] // '';
  $t->{catlines} = \@line;
  $t->{cat} = category($t->{catline} ne '' ? $t->{catline} :
    $t->{title});
  my @teams = keys %{$t->{teams}};
  $t->{nteams} = @teams;
  $t->{ncountry} = grep { country_of($_) } @teams;
  $t->{share} = $t->{ncountry} / @teams;
  $t->{trans} = ($t->{title} =~ /trans-?national/i ||
    grep { /Transnational/ } @line) ? 1 : 0;
  my $id = $k =~ /^\d+$/ ? $k : '';
  if ($id ne '' && $KIND{$id})
  {
    $t->{kind} = $KIND{$id};
    $t->{why} = 'team_tournaments.txt';
  }
  else
  {
    $t->{kind} = $t->{trans} ? 'other' :
      $t->{share} >= $SHARE ? 'national' :
      ($t->{ncountry} && ($t->{cat} eq 'JUNIORS' ||
        $t->{title} =~ /youth/i)) ? 'mixed' : 'other';
    $t->{why} = $t->{trans} ? 'transnational' :
      sprintf('%d of %d teams countries', $t->{ncountry}, $t->{nteams});
  }
  $t->{national} = $t->{kind} eq 'national' ? 1 : 0;
}

# The most common COUNTRY of the players of a team in a tournament.
my %team_country;
for my $w (keys %rows)
{
  my $c = $country_of_block{$w}[0] // next;
  $team_country{"$_->[0]|" . fold(strip_name($_->[4]))}{$c}++
    for @{$rows{$w}};
}
sub players_country
{
  my ($k, $team) = @_;
  my $m = $team_country{"$k|" . fold(strip_name($team))} // return undef;
  my ($c) = sort { $m->{$b} <=> $m->{$a} || $a cmp $b } keys %$m;
  return $c;
}

# ---- The players ----
# The lines of a name => count map, most first, wrapped.
sub tag_lines
{
  my ($tag, $m) = @_;
  my @e = map { "$_ ($m->{$_})" }
    sort { $m->{$b} <=> $m->{$a} || $a cmp $b } keys %$m;
  my @lines;
  for my $e (@e)
  {
    if (@lines && length($lines[-1]) + 2 + length($e) <= $WIDTH)
    {
      $lines[-1] .= ", $e";
    }
    else
    {
      push @lines, "$tag $e";
    }
  }
  return @lines;
}

# The written form of a team name: the most common spelling, words in
# capitals in title case if longer than three letters.
my (%spell);
for my $w (keys %rows)
{
  for my $r (@{$rows{$w}})
  {
    my $s = strip_name($r->[4]);
    $spell{fold($s)}{$s}++ if $s ne '';
  }
}
my %display;
for my $k (keys %spell)
{
  my ($s) = sort { $spell{$k}{$b} <=> $spell{$k}{$a} || $a cmp $b }
    keys %{$spell{$k}};
  $s = join ' ', map { /^[[:upper:]\W\d]{4,}$/ || /^(?:$PARTICLE)$/ ?
    lc =~ s/(?<![[:alpha:]'])([[:alpha:]])/\u$1/gr : $_ } split / /, $s;
  $display{$k} = $s;
}

my (%n, %other_country, %derived, %joint, @blank, %lines_of);
open my $out, '>', $out_file or die "Cannot write $out_file\n";
for my $bl (@blocks)
{
  my ($w, $name) = @$bl;
  next unless $rows{$w};
  my (%caps, %teams);
  for my $r (@{$rows{$w}})
  {
    my $t = $T{$r->[0]};
    my @cs;
    if ($t->{kind} ne 'other')
    {
      @cs = countries_of($r->[4]);
      $joint{strip_name($r->[4]) . ' = ' . join(' + ', @cs)}++
        if @cs == 2;
      if (! @cs && $t->{national})
      {
        my $c = prefix_country($r->[4]);
        my $how = 'name starts with it';
        if (! $c)
        {
          $c = players_country($r->[0], $r->[4]);
          $how = "players' COUNTRY";
        }
        if ($c)
        {
          @cs = ($c);
          $derived{"$r->[0] | " . strip_name($r->[4]) . " | $c | $how"}++;
        }
      }
    }
    if (@cs)
    {
      for my $c (@cs)
      {
        $caps{$t->{cat}}{$c}++;
        $other_country{$c}++
          unless grep { $_ eq $c } @{$country_of_block{$w}};
      }
      $n{caps}++;
      next;
    }
    my $s = strip_name($r->[4]);
    if ($s eq '')
    {
      push @blank, "WBF $w | $name | '$r->[4]' in $t->{title}";
      next;
    }
    $teams{$display{fold($s)}}++;
    $n{teams}++;
  }
  my @lines;
  for my $cat (@CATS)
  {
    push @lines, tag_lines("WBF_CAPS_$cat", $caps{$cat}) if $caps{$cat};
    $n{"blocks with WBF_CAPS_$cat"}++ if $caps{$cat};
  }
  push @lines, tag_lines('WBF_TEAMS', \%teams) if %teams;
  next unless @lines;
  $n{blocks}++;
  $n{'blocks with WBF_TEAMS'}++ if %teams;
  $n{lines} += @lines;
  $lines_of{$w} = \@lines;
  print $out "WBF $w | $name\n", map({ "$_\n" } @lines), "\n"
    unless $MERGE;
}
if ($MERGE)
{
  open my $in, '<', $wbf_file or die "Cannot read $wbf_file\n";
  local $/ = '';
  while (my $b = <$in>)
  {
    my ($w) = $b =~ /^WBF (\d+)$/m;
    if (defined $w)
    {
      my $ins = join '', map { "$_\n" } @{$lines_of{$w} // []};
      $b =~ s/\n+\z/\n/;
      $b =~ s/^WBF_(?:CAPS_[A-Z]+|TEAMS) .*\n/\0\n/m;
      $b =~ s/^WBF_(?:CAPS_[A-Z]+|TEAMS) .*\n//mg;
      $b =~ s/\0\n/$ins/ or
        $b .= $ins;
      $b .= "\n";
    }
    print $out $b;
  }
}
close $out;

# ---- Statistics and flags ----
open my $fl, '>', $flag_file or die "Cannot write $flag_file\n";
my @t = values %T;
my $nat = grep { $_->{national} } @t;
my $mixed = grep { $_->{kind} eq 'mixed' } @t;
print $fl "# Team rows, caps and team names from the WBF pages\n";
print $fl "# Made by wbf_teams.pl, and rewritten on each run.\n\n";
printf $fl "%d team tournaments: %d national, %d mixed, %d other " .
  "(%d by name or category transnational)\n",
  scalar @t, $nat, $mixed, @t - $nat - $mixed,
  scalar(grep { $_->{trans} } @t);
printf $fl "%d team rows: %d caps, %d team names\n",
  $n{caps} + $n{teams} + @blank, $n{caps}, $n{teams};
printf $fl "%d blocks with teams, %d lines\n", $n{blocks}, $n{lines};
printf $fl "  %d with %s\n", $n{$_} // 0, $_ =~ s/blocks with //r
  for map { "blocks with WBF_CAPS_$_" } @CATS;
printf $fl "  %d with WBF_TEAMS, %d distinct team names\n",
  $n{'blocks with WBF_TEAMS'}, scalar keys %display;

my %bycat;
$bycat{$_->{cat}}++ for grep { $_->{national} } @t;
print $fl "National tournaments by category: ",
  join(', ', map { "$_ " . ($bycat{$_} // 0) } @CATS), "\n";
print $fl "Caps for another country than the player's COUNTRY or " .
  "COUNTRY_DEPRECATED (still caps): ", join(', ', map {
  "$_ $other_country{$_}" } sort { $other_country{$b} <=>
  $other_country{$a} || $a cmp $b } keys %other_country), "\n";

sub tline
{
  my ($k) = @_;
  my $t = $T{$k};
  return sprintf "%-8s %s | %s | %s | %s", $t->{kind}, $k, $t->{title},
    $t->{catline} || '-', $t->{why};
}
sub bykey { ($a =~ /^\d+$/ ? $a : 1e9) <=> ($b =~ /^\d+$/ ? $b : 1e9) ||
  $a cmp $b }

my @border = sort bykey grep { ! $T{$_}{trans} && ! $KIND{$_} &&
  $T{$_}{share} >= 0.25 && $T{$_}{share} < 0.95 } keys %T;
print $fl "\n## Tournaments with 25% to 95% country teams, not " .
  "transnational (" . scalar(@border) . ")\n";
print $fl "# national at $SHARE and above, mixed below for youth " .
  "events; then the teams that are not countries\n";
for my $k (@border)
{
  print $fl tline($k), "\n";
  my %u = map { strip_name($_) => 1 } grep { ! country_of($_) }
    keys %{$T{$k}{teams}};
  my @x = sort keys %u;
  print $fl "    ", join(' / ', @x), "\n" if @x;
}

my @nonat = sort bykey grep { $T{$_}{national} &&
  grep { ! country_of($_) } keys %{$T{$_}{teams}} } keys %T;
my @nonat95 = grep { $T{$_}{share} >= 0.95 } @nonat;
print $fl "\n## National tournaments (95% or more countries) with " .
  "teams that are not countries (" . scalar(@nonat95) . ")\n";
for my $k (@nonat95)
{
  my %u = map { strip_name($_) => 1 } grep { ! country_of($_) }
    keys %{$T{$k}{teams}};
  print $fl tline($k), "\n    ", join(' / ', sort keys %u), "\n";
}

my @transc = sort bykey grep { $T{$_}{trans} && $T{$_}{share} >= 0.5 }
  keys %T;
print $fl "\n## Transnational tournaments with half or more country " .
  "teams (" . scalar(@transc) . ")\n";
print $fl tline($_), "\n" for @transc;

my @mixcat = sort bykey grep { @{$T{$_}{catlines}} > 1 } keys %T;
print $fl "\n## Tournaments with several category lines (" .
  scalar(@mixcat) . ")\n";
for my $k (@mixcat)
{
  print $fl tline($k), "\n    ", join(' / ', map { "$_ $catvote{$k}{$_}" }
    @{$T{$k}{catlines}}), "\n";
}

print $fl "\n## Caps from teams in national tournaments that are not " .
  "countries (" . scalar(keys %derived) . ")\n";
print $fl "# tournament | team | country | how; then the rows\n";
print $fl "$_ ($derived{$_})\n" for sort { ($a =~ /^(\d+)/)[0] <=>
  ($b =~ /^(\d+)/)[0] || $a cmp $b } keys %derived;

print $fl "\n## Joint teams, a cap for each country (" .
  scalar(keys %joint) . ")\n";
print $fl "$_ ($joint{$_})\n" for sort keys %joint;

my @mix = sort bykey grep { $T{$_}{kind} eq 'mixed' } keys %T;
print $fl "\n## Mixed tournaments: only the country teams are caps (" .
  scalar(@mix) . ")\n";
print $fl tline($_), "\n" for @mix;

print $fl "\n## Team rows without a name left (" . scalar(@blank) . ")\n";
print $fl "$_\n" for @blank;
close $fl;

my $skipped = 0;
$skipped += $_ for values %EXCEPT;
print "$n{blocks} blocks with teams; $nat of ", scalar @t,
  " tournaments national; $skipped rows skipped by " .
  "tournament_exceptions.txt\n";
