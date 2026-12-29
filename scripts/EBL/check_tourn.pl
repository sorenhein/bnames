#!/usr/bin/perl
# Check the TOURNAMENT lines of wbf.txt against the player pages.
# Every wbf.txt line must be on the page (or a deprecated number's page
# of the same block); extra page rows are fine.  The rows in
# tournament_exceptions.txt (next to this script) are skipped, so the
# wbf.txt lines for them come out as not on the page.
#
# Usage: perl check_tourn.pl wbf.txt pagedir outdir

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));
use Encode qw(decode);
use HTML::TreeBuilder;
use Unicode::Normalize qw(NFD);
use FindBin;

my ($wbf_file, $pagedir, $outdir) = @ARGV;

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

my (%block, %holder);
{
  open my $fh, '<:encoding(UTF-8)', $wbf_file or die "$wbf_file: $!";
  local $/ = '';
  while (my $b = <$fh>)
  {
    my %p = (wdep => [], tourn => []);
    my $ln = 0;
    for my $line (split /\n/, $b)
    {
      my ($tag, $val) = $line =~ /^(\S+)\s?(.*)$/ or next;
      if ($tag eq 'NAME') { $p{name} = $val }
      elsif ($tag eq 'WBF') { $p{wbf} = $val }
      elsif ($tag eq 'WBF_DEPRECATED') { push @{$p{wdep}}, $val }
      elsif ($tag eq 'TOURNAMENT')
      {
        my ($id, $year, $info) = split /\|/, $val, 3;
        push @{$p{tourn}}, { id => $id, year => $year,
          info => $info // '', text => $line };
      }
    }
    next unless defined $p{wbf};
    $block{$p{wbf}} = \%p;
    $holder{$_} = $p{wbf} for @{$p{wdep}};
  }
}

my %SECTIONS = map { $_ => 1 } (
  'Playing Record (Team Events)',
  'Playing Record (Pairs or Individual Events)');

sub clean
{
  my ($s) = @_;
  $s =~ s/\x{a0}/ /g;
  $s =~ s/\s+/ /g;
  $s =~ s/^ | $//g;
  return $s;
}

# For comparing a team or partner: no case, accents, dots or spaces.
sub ikey
{
  my ($s) = @_;
  $s =~ s/^\s*(?:pc|npc|vpc|coach|captain) of (?:team )?//i;
  $s = NFD($s);
  $s =~ s/\p{Mn}//g;
  $s = lc $s;
  $s =~ s/[^a-z0-9]//g;
  return $s;
}

# The first line of a cell, as get_wbf.pl takes it.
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

# The rows of a page: id (or undef), year, team or partner, event.
sub page_rows
{
  my ($pno) = @_;
  my $file = "$pagedir/$pno.html";
  return () unless -e $file;
  open my $fh, '<:raw', $file or die;
  my $raw = do { local $/; <$fh> };
  close $fh;
  my $tree = HTML::TreeBuilder->new_from_content(
    decode('iso-8859-1', $raw));
  my $form = $tree->look_down('_tag', 'form', 'name', 'controlfrm');
  my @rows;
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
        next if excepted($pno, $id, clean($td[0]->as_text));
        push @rows, { id => $id, year => clean($td[0]->as_text),
          info => first_line($td[3]), event => clean($td[1]->as_text),
          page => $pno };
      }
    }
  }
  $tree->delete;
  return @rows;
}

my (@missing, @year_diff, @info_diff, @nopage);
my ($nblocks, $nlines, $nok) = (0, 0, 0);

for my $wno (sort { $a <=> $b } keys %block)
{
  my $b = $block{$wno};
  next unless @{$b->{tourn}};
  $nblocks++;
  my @rows = map { page_rows($_) } ($wno, @{$b->{wdep}});
  if (! @rows)
  {
    push @nopage, "WBF $wno | $b->{name} | " . scalar(@{$b->{tourn}}) .
      " TOURNAMENT lines, no page rows";
    $nlines += @{$b->{tourn}};
    next;
  }

  for my $t (@{$b->{tourn}})
  {
    $nlines++;
    my @same;
    if ($t->{id} < 10000)
    {
      @same = grep { defined $_->{id} && $_->{id} == $t->{id} } @rows;
    }
    else
    {
      @same = grep { ! defined $_->{id} && $_->{year} eq $t->{year} }
        @rows;
    }

    my $head = "WBF $wno | $b->{name} | $t->{text}";
    if (! @same)
    {
      my @y = grep { $_->{year} eq $t->{year} } @rows;
      push @missing, $head . " | page that year: " . (join(" / ", map { ($_->{id} // "-") . ":" . $_->{info} } @y) || "none");
      next;
    }
    my @yr = grep { $_->{year} eq $t->{year} } @same;
    if (! @yr)
    {
      push @year_diff, "$head | page year " .
        join(', ', map { $_->{year} } @same);
      next;
    }
    my $k = ikey($t->{info});
    my @in = grep { ikey($_->{info}) eq $k || ikey($_->{info}) eq ikey($t->{info} =~ s|\d+$||r) } @yr;
    if (! @in)
    {
      my %seen;
      push @info_diff, "$head | page: " . join(' / ',
        grep { ! $seen{$_}++ } map { $_->{info} } @yr);
      next;
    }
    $nok++;
  }
}

sub write_list
{
  my ($file, $head, @lines) = @_;
  open my $fo, '>', "$outdir/$file" or die;
  print $fo "# $head (", scalar(@lines), ")\n";
  print $fo "$_\n" for @lines;
  close $fo;
  printf "%-18s %6d  %s\n", $file, scalar(@lines), $head;
}

print "$nblocks blocks with TOURNAMENT lines, $nlines lines, $nok fit\n";
write_list('t_missing.txt', 'Not on the page', @missing);
write_list('t_year.txt', 'On the page, other year', @year_diff);
write_list('t_info.txt', 'On the page, other team or partner',
  @info_diff);
write_list('t_nopage.txt', 'Block with lines but no page rows',
  @nopage);

# Exceptions that matched no row are probably mistyped.
my $skipped = 0;
$skipped += $_ for values %EXCEPT;
print "$skipped rows skipped by tournament_exceptions.txt\n";
print "Exception matched no row: $_\n"
  for sort grep { ! $EXCEPT{$_} } keys %EXCEPT;
