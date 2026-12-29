#!perl
# Write the new WBF player pages as wbf.txt-style blocks.
# Usage: gen_wbf2.pl wbf.txt old_pages_dir new_pages_dir out_file [calib]
# With "calib", tests the gender rule on the old pages instead.
# With "rows W ...", prints the TOURNAMENT lines of the pages W of
# old_pages_dir instead (new_pages_dir and out_file are not used).
# The rows in tournament_exceptions.txt (next to this script) are
# skipped.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));
use Encode qw(decode);
use HTML::TreeBuilder;
use Unicode::Normalize qw(NFD);
use FindBin;

my ($wbf_file, $olddir, $newdir, $outfile, $calib, @rowpages) = @ARGV;

# ---- Rows skipped when reading the pages (tournament_exceptions.txt) ----
# Keys page|tournament|year; the value counts the rows skipped.
my %EXCEPT;
{
  my $file = "$FindBin::Bin/tournament_exceptions.txt";
  open my $fh, '<', $file or die "Cannot read $file\n";
  while (my $l = <$fh>)
  {
    next if $l =~ /^\s*(?:#|$)/;
    my ($p, $t, $y) = map { defined ? s/^\s+|\s+$//gr : undef }
      (split /\|/, $l)[0 .. 2];
    die "$file, line $.: expected page|tournament|year|why\n"
      unless defined $y && $p =~ /^\d+$/ && $t =~ /^(?:\d+|-)$/ &&
        $y =~ /^\d{4}$/;
    die "$file, line $.: repeated\n" if exists $EXCEPT{"$p|$t|$y"};
    $EXCEPT{"$p|$t|$y"} = 0;
  }
}

# True (and counted) if the row of the page is an exception.
sub excepted
{
  my ($pno, $id, $year) = @_;
  my $k = "$pno|" . ($id // '-') . "|$year";
  return 0 unless exists $EXCEPT{$k};
  $EXCEPT{$k}++;
  return 1;
}

# ---- Merge plan (scripts/EBL/merge_plan.txt) ----
my %SKIP = map { $_ => 1 } (78169, 41383, 231876, 233278);
my %EXTRA = (
  227724 => ["WBF_DEPRECATED 222034", "NBO POL21285"],
  229657 => ["WBF_DEPRECATED 20288", "NBO GER40369",
    "COUNTRY_DEPRECATED Germany"]);
my %GENDER = (228318 => 'M');

# ---- wbf.txt ----
my (%known, %gname, %block_country);
{
  open my $fh, '<', $wbf_file or die;
  local $/ = '';
  while (my $b = <$fh>)
  {
    my ($w) = $b =~ /^WBF (\d+)$/m or next;
    $known{$w} = 1;
    $known{$_} = 1 for $b =~ /^WBF_(?:DEPRECATED|DELETED) (\d+)$/mg;
    my ($n) = $b =~ /^NAME (.*)$/m;
    my ($g) = $b =~ /^GENDER (\S+)$/m;
    my ($c) = $b =~ /^COUNTRY (.*)$/m;
    $block_country{$w} = $c;
    my $k = given_key($n // '');
    $gname{$k}{$g}++ if $k ne '' && defined $g && $g =~ /^[MF]$/;
  }
}

sub fold
{
  my $s = NFD(lc shift);
  $s =~ s/\p{Mn}//g;
  $s =~ tr/øłđ/old/;
  $s =~ s/[^a-z]//g;
  return $s;
}

# The first given name: the first word before the surname in capitals.
sub given_key
{
  my ($name) = @_;
  $name =~ s/\([^)]*\)//g;
  my @w = split ' ', $name;
  for my $x (@w)
  {
    last if $x =~ /^[^a-z]*$/ && $x =~ /[A-Z]{2}/;   # surname
    next if $x =~ /^(?:dr|mr|mrs|ms|prof)\.?$/i;
    my $k = fold($x);
    return $k if length $k > 1;
  }
  return '';
}

sub name_gender
{
  my $k = given_key(shift);
  my $m = $gname{$k}{M} // 0;
  my $f = $gname{$k}{F} // 0;
  return 'M' if $m >= 2 && $f * 10 <= $m;
  return 'F' if $f >= 2 && $m * 10 <= $f;
  return '';
}

sub clean
{
  my ($s) = @_;
  $s =~ s/\x{a0}/ /g;
  $s =~ s/\s+/ /g;
  $s =~ s/^ | $//g;
  return $s;
}

my %SECTIONS = map { $_ => 1 } (
  'Playing Record (Team Events)',
  'Playing Record (Pairs or Individual Events)');
my $ROLE = qr/^(?:npc|ncp|co-npc|asst\.? npc|vpc|pc|coach|captain|
  manager)\s+of\b/ix;

sub first_line
{
  my ($td) = @_;
  my $html = $td->as_HTML;
  $html =~ s/<br\s*\/?>/\x{1}/gi;
  my $t = HTML::TreeBuilder->new_from_content($html);
  my $text = $t->as_text;
  $t->delete;
  my ($first) = split /\x{1}/, $text;
  return clean($first // '');
}

# Everything we take from a page.
sub read_page
{
  my ($file) = @_;
  open my $fh, '<:raw', $file or return;
  my $raw = do { local $/; <$fh> };
  close $fh;
  my $c = decode('iso-8859-1', $raw);
  return unless $c =~ /people-finder-top/;
  my ($pno) = $file =~ /(\d+)\.html$/;
  my %p;
  ($p{name}) = $c =~ /people-finder-top">(.*?)<\/h3>/s;
  $p{name} = clean($p{name});
  ($p{country}) = $c =~ /<span class="country">(.*?)<\/span>/s;
  $p{country} = clean(($p{country} // q{}) =~ s/<[^>]+>//gr =~ s/&nbsp;/ /gr);
  ($p{code}) = $c =~ /WBF&nbsp;Code<\/label><\/div>\s*<div[^>]*><strong>\s*([^<]*?)\s*(?:<|$)/s;
  $p{code} //= '';
  my ($y) = $c =~ /<strong>[^<]*<br>\s*\(([^)]*)\)/;
  $p{years} = $y // '';
  $p{deceased} = $c =~ /<i>Deceased<\/i>/ ? 1 : 0;

  # Ranking grid.
  my %r;
  if ($c =~ /<label>Category<\/label>(.*?)(?:<!--col-md-3-->|table-titlerow|In each category)/s)
  {
    my @rows = split /<div class="row">/, $1;
    my @cats = map { uc =~ s/SENIORS/SENIOR/r }
      (shift(@rows) =~ />\s*(\w+)\s*<\/a>/g);
    for my $row (@rows)
    {
      my ($lab) = $row =~ /<label>(.*?)<\/label>/ or next;
      my @v = $row =~ /<div class="col-md-\d+ col-xs-\d+">(.*?)<\/div>/gs;
      shift @v;
      for my $i (0 .. $#cats)
      {
        my $x = $v[$i] // '';
        $x =~ s/<[^>]+>//g;
        $x =~ s/\s+//g;
        $r{$cats[$i]}{lc $lab} = $x;
      }
    }
    $r{$_} //= {} for @cats;
  }
  $p{rank} = \%r;

  # Playing records.
  my @rows;
  my $tree = HTML::TreeBuilder->new_from_content($c);
  my $form = $tree->look_down('_tag', 'form', 'name', 'controlfrm');
  my $women = 0;
  if ($form)
  {
    my @titles = $form->look_down('_tag', 'table', 'class',
      qr/table-titlerow/);
    my @tables = $form->look_down('_tag', 'table', 'class',
      qr/table-edit/);
    for my $i (0 .. $#titles)
    {
      next unless $SECTIONS{clean($titles[$i]->as_text)};
      my $table = $tables[$i] or next;
      for my $tr ($table->look_down('_tag', 'tr'))
      {
        my @td = $tr->look_down('_tag', 'td');
        next unless @td >= 4;
        my $a = $td[1]->look_down('_tag', 'a');
        my $id;
        ($id) = ($a->attr('href') // '') =~ /qtournid=(\d+)/ if $a;
        my $info = first_line($td[3]);
        my $event = clean($td[1]->as_text);
        next if excepted($pno, $id, clean($td[0]->as_text));
        push @rows, { id => $id, year => clean($td[0]->as_text),
          info => $info, event => $event };
        $women = 1 if $info !~ $ROLE && clean($td[3]->as_text) !~ $ROLE
          && ($event =~ /\b(?:Women|Ladies)/i
            || clean($td[3]->as_text) =~ /\bWomen team$/i);
      }
    }
  }
  $tree->delete;
  $p{rows} = \@rows;
  $p{women} = $women;
  return \%p;
}

sub has_values { my $q = shift; $q && ($q->{mp} ne '' || $q->{rank} ne '') }

# Gender: Women category, then a women's event, then the first name,
# then an Open category, else ?.
sub gender
{
  my ($p) = @_;
  my %r = %{$p->{rank}};
  return ('F', 'women category') if exists $r{WOMEN};
  return ('F', 'women event') if $p->{women};
  my $g = name_gender($p->{name});
  return ($g, 'first name') if $g ne '';
  return ('M', 'open category') if exists $r{OPEN};
  return ('?', 'unknown');
}

# ---- Country names: page name -> wbf.txt name, from the old pages ----
sub country_map
{
  my %votes;
  opendir my $dh, $olddir or die;
  for my $f (grep /^\d+\.html$/, readdir $dh)
  {
    my ($w) = $f =~ /(\d+)/;
    next unless defined $block_country{$w};
    open my $fh, '<:raw', "$olddir/$f" or next;
    my $raw = do { local $/; <$fh> };
    my ($pc) = decode('iso-8859-1', $raw) =~
      /<span class="country">(.*?)<\/span>/s or next;
    $pc = clean($pc =~ s/<[^>]+>//gr =~ s/&nbsp;/ /gr);
    next if $pc eq '';
    $votes{$pc}{$block_country{$w}}++;
  }
  my %map;
  for my $pc (keys %votes)
  {
    my ($best) = sort { $votes{$pc}{$b} <=> $votes{$pc}{$a} }
      keys %{$votes{$pc}};
    $map{$pc} = $best;
  }
  return \%map;
}

if (($calib // q{}) eq q{calib})
{
  my (%t, $n);
  opendir my $dh, $olddir or die;
  my %g;
  open my $fh, '<', $wbf_file or die;
  { local $/ = ''; while (my $b = <$fh>) { my ($w) = $b =~ /^WBF (\d+)$/m;
    my ($x) = $b =~ /^GENDER (\S+)$/m; $g{$w} = $x if $w } }
  for my $f (grep /^\d+\.html$/, readdir $dh)
  {
    my ($w) = $f =~ /(\d+)/;
    next unless $g{$w} && $g{$w} ne '?';
    next if ++$n % 5;                     # a sample, for speed
    my $p = read_page("$olddir/$f") or next;
    my ($gg, $why) = gender($p);
    $t{$why}{$gg eq $g{$w} ? 'right' : ($gg eq '?' ? 'unknown' : 'WRONG')}++;
  }
  for my $why (sort keys %t)
  {
    print "$why: ", join('  ', map { "$_=$t{$why}{$_}" }
      sort keys %{$t{$why}}), "\n";
  }
  exit;
}

if (($calib // '') eq 'rows')
{
  for my $w (@rowpages)
  {
    my $p = read_page("$olddir/$w.html");
    if (! $p) { print "WBF $w: no page\n"; next }
    print "WBF $w $p->{name}\n";
    print "  TOURNAMENT ", ($_->{id} // '-'), "|$_->{year}|$_->{info}\n"
      for @{$p->{rows}};
  }
  my $n = 0;
  $n += $_ for values %EXCEPT;
  print "$n rows skipped by tournament_exceptions.txt\n";
  exit;
}

my $cmap = country_map();

opendir my $dh, $newdir or die;
my @pages = sort { $a <=> $b } map { /^(\d+)\.html$/ ? $1 : () }
  readdir $dh;
closedir $dh;

my (%n, @notes);
open my $out, '>', $outfile or die;
for my $w (@pages)
{
  if ($known{$w}) { $n{q{already in wbf.txt}}++; push @notes, "WBF $w | already in wbf.txt, left out"; next }
  if ($SKIP{$w}) { $n{'skipped by the merge plan'}++; next }
  my $p = read_page("$newdir/$w.html");
  if (! $p) { $n{'no name'}++; next }

  my @b;
  push @b, "NAME $p->{name}";
  if ($p->{years} =~ /^(\d{4}|\?\?)-(\d{4})$/)
  {
    push @b, "BIRTH_EXACT $1" if $1 ne '??';
    push @b, "DEATH_EXACT $2";
  }
  elsif ($p->{deceased})
  {
    push @b, "DECEASED 2026";
  }
  elsif ($p->{years} ne '')
  {
    push @notes, "WBF $w | $p->{name} | years not read: ($p->{years})";
  }

  my $country = $cmap->{$p->{country}} // $p->{country};
  push @notes, "WBF $w | $p->{name} | country '$p->{country}' kept as is"
    unless exists $cmap->{$p->{country}};
  push @b, "COUNTRY $country";
  push @b, grep { /^COUNTRY_DEPRECATED/ } @{$EXTRA{$w} // []};
  push @b, "WBF $w";
  push @b, grep { /^WBF_DEPRECATED/ } @{$EXTRA{$w} // []};

  my $code = $p->{code};
  if ($code =~ /\S\s+\S/)
  {
    push @notes, "WBF $w | $p->{name} | NBO '" . ($code =~ s|\s+| |gr) . "' written without spaces";
    $code =~ s/\s+//g;
  }
  $code =~ s/\s+//g;
  if ($code =~ /^[A-Z]{3}(?:&|.*\d)/) { push @b, "NBO $code" }
  elsif ($code ne q{}) { push @notes, "WBF $w | $p->{name} | NBO '$code' left out (no member number)" }
  push @b, grep { my $x = $_; /^NBO / && ! grep { $_ eq $x } @b } @{$EXTRA{$w} // []};

  my ($g, $why) = gender($p);
  if ($GENDER{$w}) { ($g, $why) = ($GENDER{$w}, 'merge plan') }
  $n{"gender $g from $why"}++;
  push @b, "GENDER $g";

  for my $cat (qw(OPEN WOMEN MIXED SENIOR))
  {
    my $q = $p->{rank}{$cat};
    next unless has_values($q);
    push @b, "WBF_$cat 2026-12|$q->{rank}|$q->{title}|$q->{mp}|$q->{pp}";
    $n{"WBF_$cat lines"}++;
  }

  for my $r (@{$p->{rows}})
  {
    if (! defined $r->{id})
    {
      push @notes, "WBF $w | $p->{name} | row without a link left out: " .
        "$r->{year} $r->{event} | $r->{info}";
      next;
    }
    push @b, "TOURNAMENT $r->{id}|$r->{year}|$r->{info}";
    $n{'TOURNAMENT lines'}++;
  }

  print $out join("\n", @b), "\n\n";
  $n{'blocks written'}++;
}
close $out;

{
  my $x = 0;
  $x += $_ for values %EXCEPT;
  $n{'rows skipped by tournament_exceptions.txt'} = $x if $x;
}
print "$n{$_} $_\n" for sort keys %n;
print "$_\n" for @notes;
