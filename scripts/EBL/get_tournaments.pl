#!perl

# Collects the tournaments from the WBF player pages in
# ~/data/EBL/players and writes one text block per tournament, with
# tags in the style of wbf.txt, to ~/data/EBL/player_tournaments.txt.
#
#   perl get_tournaments.pl
#
# The rows come from the sections Playing Record (Team Events),
# Playing Record (Pairs or Individual Events), Other Team Events
# Positions and Other Events Positions (Team events).  The other
# sections (Technical Record, Administrative Positions, ...) have no
# tournament numbers and are left out for now.
#
# A tournament is identified by the qtournid of its link.  Rows
# without a link are grouped by year, name and second line, and these
# groups get numbers from 10000 up, in the order of year, name and
# second line.
#
# The tags of a block:
#
#   WBF_TOURNAMENT_NUMBER  qtournid, or an allocated number (10000+)
#   WBF_TOURNAMENT_NAME    first line of the event cell
#   YEAR                   year column
#   YEAR_IN_SUBLINE        only if the second line has another year
#   LOCATION               second line before the year
#   ORGANIZER              WBF or EBL, if written after the year
#   SUBLINE_NAME           second line before " - ", if it has no year
#   EVENT                  second line after " - ", up to the stage
#   STAGE                  the rest, e.g. Final B or Consolation
#   AGE                    Open, Juniors, Seniors, Schools, Youngsters,
#                          University, Youth, U16, U21, U26, ...
#   GENDER                 Open (no restriction), Men, Women or Mixed
#   SUBLINE                the second line, if it did not parse
#   FORM                   Teams, Pairs or Individual (from the link)
#   SITE                   worldbridge.org, eurobridge.org or none
#   LINK                   the link, with the host
#   PLAYERS                players on a playing row
#   NONPLAYING             players with only a role, e.g. npc or coach
#   ROLE                   counts of each role (npc, coach, pc, ...)
#   ENTRIES                distinct teams, or distinct pairs
#   TEAM_CATEGORY          second line of the team cell (Open team ...)
#
# AGE and GENDER come from the first of EVENT, TEAM_CATEGORY,
# WBF_TOURNAMENT_NAME and SUBLINE_NAME that says anything about them
# (so "World Youth Open Championships" with EVENT Open Teams is AGE
# Youth), and are Open if none does.
#
# When the pages disagree about a tag, each value is given with its
# count in brackets, most frequent first.

use strict;
use warnings;
use v5.10;

use HTML::TreeBuilder;
use Encode;

die "Usage: perl get_tournaments.pl\n" unless $#ARGV == -1;

my $indir = "$ENV{HOME}/data/EBL/players";
my $output_file = "$ENV{HOME}/data/EBL/player_tournaments.txt";

my $FIRST_ALLOCATED = 10000;

my %SECTIONS = map { $_ => 1 } (
  'Playing Record (Team Events)',
  'Playing Record (Pairs or Individual Events)',
  'Other Team Events Positions',
  'Other Events Positions (Team events)');

# Roles in a team cell: "npc of DENMARK", "pc of team CHINA", ...
my $ROLE_RE = qr/^(npc|ncp|co-npc|asst\.? npc|ass\. npc|vpc|pc|coach|coah|
  captain|manager)\s+of\s+(?:team\s+)?(.*)$/xi;

my %tourn;   # key -> data
my $files = 0;

opendir my $dh, $indir or die "Cannot open $indir: $!";
my @pages = sort { $a <=> $b }
  map { /^(\d+)\.html$/ ? $1 : () } readdir $dh;
closedir $dh;

for my $pno (@pages)
{
  read_page($pno);
  $files++;
  print STDERR "$files pages\r" if $files % 1000 == 0;
}
print STDERR "\n";

my @keys = assign_numbers();
write_output(\@keys);

say scalar(@keys), " tournaments from $files pages into $output_file";
exit;


sub read_page
{
  my ($pno) = @_;

  my $file = "$indir/$pno.html";
  open my $fh, '<:raw', $file or die "Cannot open $file: $!";
  my $raw = do { local $/; <$fh> };
  close $fh;

  my $tree = HTML::TreeBuilder->new_from_content(
    decode('iso-8859-1', $raw));
  my $form = $tree->look_down("_tag", "form", "name", "controlfrm");
  if (! $form)
  {
    $tree->delete;
    return;
  }

  my @titles = $form->look_down("_tag", "table", "class",
    qr/table-titlerow/);
  my @tables = $form->look_down("_tag", "table", "class", qr/table-edit/);
  warn "$pno: " . scalar(@titles) . " headings, " . scalar(@tables) .
    " tables\n" unless $#titles == $#tables;

  for my $i (0 .. $#titles)
  {
    my $heading = clean($titles[$i]->as_text);
    next unless $SECTIONS{$heading};
    my $table = $tables[$i] or next;

    for my $tr ($table->look_down("_tag", "tr"))
    {
      my @td = $tr->look_down("_tag", "td");
      next unless @td >= 4;
      read_row($pno, $heading, \@td);
    }
  }

  $tree->delete;
}


sub read_row
{
  my ($pno, $heading, $td_ref) = @_;
  my ($td_year, $td_event, undef, $td_info) = @$td_ref;

  my $year = clean($td_year->as_text);

  my ($name, $sub) = lines($td_event);
  my $a = $td_event->look_down("_tag", "a");
  my ($link, $number, $site, $form) = ('', undef, 'none', '');
  if ($a)
  {
    $link = $a->attr('href') // '';
    $number = $1 if $link =~ /qtournid=(\d+)/;
    $site = $1 if $link =~ m{//(?:www\.)?([^/]+)/};
    $form = ($link =~ /teamchamp/i ? 'Teams' :
      $link =~ /pairschamp/i ? 'Pairs' :
      $link =~ /indivchamp/i ? 'Individual' : 'other');
  }
  else
  {
    $form = ($heading =~ /Team/ ? 'Teams' : 'Pairs or Individual');
  }

  my $key = (defined $number ? $number : "U|$year|$name|$sub");
  my $t = ($tourn{$key} //= { number => $number, players => {},
    nonplaying => {}, entries => {} });

  $t->{name}{$name}++;
  $t->{year}{$year}++;
  $t->{form}{$form}++;
  $t->{site}{$site}++;
  $t->{link}{$link}++ if $link ne '';
  $t->{sort} //= "$year|$name|$sub";

  # "Location 1994 - Mixed Pairs - Consolation", also with the
  # organizer after the year ("Wroclaw2024WBF - Under-31 Teams"), or
  # without location and year ("4th European Winter Games - Open
  # Teams").
  my $rest;
  if ($sub =~ /^(.*?)\s*(\d{4})\s*(WBF|EBL)?\s+-\s+(.*)$/)
  {
    my ($loc, $syear, $org);
    ($loc, $syear, $org, $rest) = ($1, $2, $3, $4);
    $t->{location}{$loc}++ if $loc ne '';
    $t->{subyear}{$syear}++ if $syear ne $year;
    $t->{organizer}{$org}++ if defined $org;
  }
  elsif ($sub =~ /^(.*?)\s+-\s+(.*)$/)
  {
    $t->{subname}{$1}++;
    $rest = $2;
  }
  else
  {
    $t->{subline}{$sub}++;
  }

  if (defined $rest)
  {
    my ($event, $stage) = split /\s+-\s+/, $rest, 2;
    # The pages from www.worldbridge.org run words together
    # ("OpenTeams", "Under-26Teams").
    $event =~ s/([a-z0-9])([A-Z])/$1 $2/g;
    $t->{event}{$event}++;
    $t->{stage}{$stage}++ if defined $stage;
  }

  # Team or partner.
  my ($info, $category) = lines($td_info);
  my $role;
  if ($info =~ $ROLE_RE)
  {
    $role = lc $1;
    $info = $2;
  }

  if ($heading =~ /^Playing Record/ && ! $role)
  {
    $t->{players}{$pno} = 1;
  }
  else
  {
    $t->{nonplaying}{$pno} = 1;
    $t->{role}{$role // 'none'}++;
  }

  if ($form eq 'Teams' || $heading =~ /Team/)
  {
    $t->{entries}{"team|$info"} = 1 if $info ne '';
    $t->{category}{$category}++ if defined $category && $category ne '';
  }
  elsif (! $role)
  {
    # A pair is the player and the partner, by number if linked.
    my $pa = $td_info->look_down("_tag", "a");
    my $partner = ($pa && ($pa->attr('href') // '') =~ /qryid=(\d+)/ ?
      $1 : $info);
    $t->{entries}{"pair|" . join('|', sort ($pno, $partner))} = 1;
  }
}


# The text lines of a cell, split at <br>.

sub lines
{
  my ($elem) = @_;
  my $html = $elem->as_HTML;
  my @lines;
  for my $part (split /<br\s*\/?>/i, $html)
  {
    my $t = HTML::TreeBuilder->new_from_content($part);
    push @lines, clean($t->as_text);
    $t->delete;
  }
  @lines = ('') unless @lines;
  $lines[1] //= '';
  return @lines;
}


sub clean
{
  my ($s) = @_;
  $s =~ s/\x{A0}/ /g;
  $s =~ s/\s+/ /g;
  $s =~ s/^ | $//g;
  return $s;
}


sub assign_numbers
{
  my @unlinked = sort { $tourn{$a}{sort} cmp $tourn{$b}{sort} }
    grep { ! defined $tourn{$_}{number} } keys %tourn;

  my $next = $FIRST_ALLOCATED;
  for my $key (@unlinked)
  {
    die "Allocated number $next is a real qtournid" if $tourn{$next};
    $tourn{$key}{number} = $next++;
    $tourn{$key}{allocated} = 1;
  }

  return sort { $tourn{$a}{number} <=> $tourn{$b}{number} } keys %tourn;
}


sub write_output
{
  my ($keys_ref) = @_;

  open my $fo, '>:encoding(UTF-8)', $output_file
    or die "Cannot write $output_file: $!";

  for my $key (@$keys_ref)
  {
    my $t = $tourn{$key};

    say $fo "WBF_TOURNAMENT_NUMBER $t->{number}",
      ($t->{allocated} ? " (allocated, no link)" : "");
    tag($fo, 'WBF_TOURNAMENT_NAME', $t->{name});
    tag($fo, 'YEAR', $t->{year});
    tag($fo, 'YEAR_IN_SUBLINE', $t->{subyear});
    tag($fo, 'LOCATION', $t->{location});
    tag($fo, 'ORGANIZER', $t->{organizer});
    tag($fo, 'SUBLINE_NAME', $t->{subname});
    tag($fo, 'EVENT', $t->{event});
    tag($fo, 'STAGE', $t->{stage});
    tag($fo, 'AGE', classify($t, \&age_of));
    tag($fo, 'GENDER', classify($t, \&gender_of));
    tag($fo, 'SUBLINE', $t->{subline});
    tag($fo, 'FORM', $t->{form});
    tag($fo, 'SITE', $t->{site});
    tag($fo, 'LINK', $t->{link});

    say $fo "PLAYERS ", scalar(keys %{$t->{players}});
    my $np = grep { ! $t->{players}{$_} } keys %{$t->{nonplaying}};
    say $fo "NONPLAYING $np" if $np;
    if ($t->{role})
    {
      say $fo "ROLE ", join(', ', map { "$_ $t->{role}{$_}" }
        sort { $t->{role}{$b} <=> $t->{role}{$a} || $a cmp $b }
        keys %{$t->{role}});
    }
    say $fo "ENTRIES ", scalar(keys %{$t->{entries}});
    tag($fo, 'TEAM_CATEGORY', $t->{category});
    print $fo "\n";
  }

  close $fo;
}


# AGE or GENDER from the first source that has one: the values of
# EVENT, TEAM_CATEGORY, the name and SUBLINE_NAME, with their counts.

sub classify
{
  my ($t, $fn) = @_;

  for my $field (qw(event category name subname))
  {
    my %found;
    for my $text (keys %{$t->{$field} // {}})
    {
      my $v = $fn->($text);
      $found{$v} += $t->{$field}{$text} if defined $v;
    }
    return \%found if %found;
  }
  return { Open => 1 };
}


sub age_of
{
  my ($text) = @_;
  return "U$1" if $text =~ /\bUnder[- ]?(\d+)/i || $text =~ /\bU(\d\d)\b/;
  return 'Juniors' if $text =~ /\bJuniors?\b/i;
  return 'Seniors' if $text =~ /\bSeniors?\b/i;
  return 'Schools' if $text =~ /\bSchools?\b/i;
  return 'Youngsters' if $text =~ /\bYoungsters?\b/i;
  return 'University' if $text =~ /\bUniversit/i;
  return 'Students' if $text =~ /\bStudents?\b/i;
  return 'Youth' if $text =~ /\bYouth\b/i;
  return undef;
}


sub gender_of
{
  my ($text) = @_;
  return 'Women' if $text =~ /\b(Women|Ladies)\b/i;
  return 'Men' if $text =~ /\bMen\b/i;
  return 'Mixed' if $text =~ /\bMixed\b/i;
  return undef;
}


# One line if all pages agree, otherwise one line per value with its
# count, most frequent first.

sub tag
{
  my ($fo, $tag, $h) = @_;
  return unless $h && %$h;

  my @values = sort { $h->{$b} <=> $h->{$a} || $a cmp $b } keys %$h;
  if (@values == 1)
  {
    say $fo "$tag $values[0]";
  }
  else
  {
    say $fo "$tag $_ [$h->{$_}]" for @values;
  }
}
