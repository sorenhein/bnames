#!/usr/bin/perl
# The playing years of each wbf.txt block from the WBF player pages:
# the rows of "Playing Record (Team Events)" and "Playing Record (Pairs
# or Individual Events)" on the pages of its WBF and WBF_DEPRECATED
# numbers, without the rows in tournament_exceptions.txt.  Each
# tournament (qtournid, or year and event for a row without a link)
# counts once.
#
# The years become one WBF_ACTIVE line of ranges: a new range starts
# after a gap of more than GAP years (default 8; the world events are
# every four years, so a gap of 8 is one missed cycle).  Each range has
# its number of tournaments, and a single year stands alone:
#
#   WBF_ACTIVE 1984 (1), 1993-2017 (26)
#
# Usage: perl wbf_active.pl wbf.txt out.txt pagedir [pagedir ...]
#        GAP=10 perl wbf_active.pl ...
#        MERGE=1 perl wbf_active.pl ...
#
# out.txt has a block for each wbf.txt block with rows:
#   WBF 280 | Wolf STAHL
#   WBF_ACTIVE 1984 (1), 1993-2017 (26)
#
# With MERGE=1, out.txt is instead wbf.txt with the WBF_ACTIVE line in
# each block with rows, in place of the old one, or else before the
# first WBF_PARTNERS, WBF_CAPS_* or WBF_TEAMS line (at the end if
# there is none).  An old WBF_ACTIVE line is removed if the pages have
# no rows.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));
use Encode qw(decode);
use HTML::TreeBuilder;
use FindBin;

my ($wbf_file, $out_file, @pagedirs) = @ARGV;
die "Usage: wbf_active.pl wbf.txt out.txt pagedir [pagedir ...]\n"
  unless @pagedirs;
my $GAP = $ENV{GAP} // 8;
die "GAP must be a whole number\n" unless $GAP =~ /^\d+$/;

my $MERGE = $ENV{MERGE} // 0;

# The ranges of a year => count map.
sub active_ranges
{
  my ($years) = @_;
  my @c;
  my $prev;
  for my $y (sort { $a <=> $b } keys %$years)
  {
    push @c, [$y, $y, 0] if ! defined $prev || $y - $prev > $GAP;
    $c[-1][1] = $y;
    $c[-1][2] += $years->{$y};
    $prev = $y;
  }
  return map { ($_->[0] == $_->[1] ? $_->[0] : "$_->[0]-$_->[1]") .
    " ($_->[2])" } @c;
}

# ---- Rows skipped when reading the pages (tournament_exceptions.txt) ----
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
    $EXCEPT{"$p|$t|$y"} = 0;
  }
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

# The rows of a page: [tournament key, year].
sub page_rows
{
  my ($pno) = @_;
  my ($file) = grep { -e } map { "$_/$pno.html" } @pagedirs;
  return () unless $file;
  open my $fh, '<:raw', $file or die;
  my $raw = do { local $/; <$fh> };
  close $fh;
  return () unless $raw =~ /controlfrm/;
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
        my $year = clean($td[0]->as_text);
        next unless $year =~ /^\d{4}$/;
        my $k = "$pno|" . ($id // '-') . "|$year";
        if (exists $EXCEPT{$k}) { $EXCEPT{$k}++; next }
        push @rows, [($id // "$year " . clean($td[1]->as_text)), $year];
      }
    }
  }
  $tree->delete;
  return @rows;
}

open my $in, '<', $wbf_file or die "Cannot read $wbf_file\n";
open my $out, '>', $out_file or die "Cannot write $out_file\n";
my ($nblocks, $nwith, %nlines) = (0, 0);
{
  local $/ = '';
  while (my $b = <$in>)
  {
    my ($w) = $b =~ /^WBF (\d+)$/m;
    if (! defined $w)
    {
      print $out $b if $MERGE;
      next;
    }
    my ($name) = $b =~ /^NAME (.*)$/m;
    $nblocks++;
    my %seen;
    my %years;
    for my $pno ($w, $b =~ /^WBF_DEPRECATED (\d+)$/mg)
    {
      for my $r (page_rows($pno))
      {
        next if $seen{$r->[0]}++;
        $years{$r->[1]}++;
      }
    }
    my @ranges = %years ? active_ranges(\%years) : ();
    my $line = @ranges ? "WBF_ACTIVE " . join(', ', @ranges) . "\n" : '';
    if ($MERGE)
    {
      $b =~ s/\n+\z/\n/;
      $b =~ s/^WBF_ACTIVE .*\n/\0\n/m;
      $b =~ s/^WBF_ACTIVE .*\n//mg;
      $b =~ s/\0\n/$line/ or
        $b =~ s/^(?=WBF_PARTNERS |WBF_CAPS_|WBF_TEAMS )/$line/m or
        $b .= $line;
      print $out "$b\n";
    }
    next unless @ranges;
    $nwith++;
    $nlines{scalar @ranges}++;
    print $out "WBF $w | $name\n$line\n" unless $MERGE;
  }
}
close $out;

my $skipped = 0;
$skipped += $_ for values %EXCEPT;
print "$nblocks blocks, $nwith with playing rows (gap > $GAP years)\n";
print "  $nlines{$_} with $_ range", ($_ == 1 ? '' : 's'), "\n"
  for sort { $a <=> $b } keys %nlines;
print "$skipped rows skipped by tournament_exceptions.txt\n";
print "Exception matched no row: $_\n"
  for sort grep { ! $EXCEPT{$_} } keys %EXCEPT;
