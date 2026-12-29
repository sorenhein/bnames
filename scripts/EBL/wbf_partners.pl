#!/usr/bin/perl
# The pairs partners of each wbf.txt block from the WBF player pages:
# the rows of "Playing Record (Pairs or Individual Events)" on the
# pages of its WBF and WBF_DEPRECATED numbers, without the rows in
# tournament_exceptions.txt.  Each tournament counts once for each
# partner (a later stage may be with another partner).  A partner
# is the WBF number the row links to, taken to the block that has it
# as WBF, WBF_DEPRECATED or WBF_DELETED.  A link to a partner whose
# own row is in tournament_exceptions.txt is dropped.
#
# The partners become WBF_PARTNERS lines, most tournaments together
# first, then by number, and a new line where one would pass 72
# columns:
#
#   WBF_PARTNERS 12345 (4), 678 (1)
#
# Usage: perl wbf_partners.pl wbf.txt out.txt pagedir [pagedir ...]
#        MERGE=1 perl wbf_partners.pl ...
#
# out.txt has a block for each wbf.txt block with partners:
#   WBF 536 | Alan M. HIRON
#   WBF_PARTNERS 16324 (3), 91 (1), ...
#
# With MERGE=1, out.txt is instead wbf.txt with the WBF_PARTNERS lines
# in each block with partners, in place of the old ones, or else
# before the first WBF_CAPS_* or WBF_TEAMS line (at the end if there
# is none).  Old WBF_PARTNERS lines are removed if the pages have no
# partners.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));
use FindBin;

my ($wbf_file, $out_file, @pagedirs) = @ARGV;
die "Usage: wbf_partners.pl wbf.txt out.txt pagedir [pagedir ...]\n"
  unless @pagedirs;
my $MERGE = $ENV{MERGE} // 0;
my $WIDTH = 72;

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

# The blocks, and each number (also old ones) to its block's number.
my (@blocks, %main);
{
  open my $in, '<', $wbf_file or die "Cannot read $wbf_file\n";
  local $/ = '';
  @blocks = <$in>;
  close $in;
  for my $b (@blocks)
  {
    my ($w) = $b =~ /^WBF (\d+)$/m or next;
    $main{$w} = $w;
    $main{$_} //= $w for $b =~ /^WBF_(?:DEPRECATED|DELETED) (\d+)$/mg;
  }
}

# The pairs rows of a page: [tournament key, partner number or undef].
my ($nrows, $nolink, $self, $dropped, %unknown) = (0, 0, 0, 0);
sub page_rows
{
  my ($pno) = @_;
  my ($file) = grep { -e } map { "$_/$pno.html" } @pagedirs;
  return () unless $file;
  open my $fh, '<:raw', $file or die;
  my $c = do { local $/; <$fh> };
  close $fh;
  my ($sec) = $c =~
    /Playing Record \(Pairs or Individual Events\)(.*?)(?:table-titlerow|<\/form>)/s
    or return ();
  my @rows;
  for my $tr ($sec =~ /<tr>(.*?)<\/tr>/sg)
  {
    my ($year) = $tr =~ /<td>\s*(\d{4})\s*<\/td>/ or next;
    my ($id) = $tr =~ /qtournid=(\d+)/;
    my $k = "$pno|" . ($id // '-') . "|$year";
    if (exists $EXCEPT{$k}) { $EXCEPT{$k}++; next }
    my ($q) = $tr =~ /person\/\?qryid=(\d+)/;
    # A row skipped on the partner's page drops the link from this side
    # too, but the row itself still counts.
    if (defined $q && exists $EXCEPT{"$q|" . ($id // '-') . "|$year"})
    {
      $dropped++;
      undef $q;
    }
    push @rows, [($id // "$year $tr"), $q];
  }
  return @rows;
}

# The WBF_PARTNERS lines of a partner => count map.
sub partner_lines
{
  my ($pc) = @_;
  my @e = map { "$_ ($pc->{$_})" }
    sort { $pc->{$b} <=> $pc->{$a} || $a <=> $b } keys %$pc;
  my @lines;
  for my $e (@e)
  {
    if (@lines && length($lines[-1]) + 2 + length($e) <= $WIDTH)
    {
      $lines[-1] .= ", $e";
    }
    else
    {
      push @lines, "WBF_PARTNERS $e";
    }
  }
  return @lines;
}

open my $out, '>', $out_file or die "Cannot write $out_file\n";
my ($nblocks, $nwith, $nentries, $nlines, %nl) = (0, 0, 0, 0);
for my $b (@blocks)
{
  my ($w) = $b =~ /^WBF (\d+)$/m;
  if (! defined $w)
  {
    print $out $b if $MERGE;
    next;
  }
  my ($name) = $b =~ /^NAME (.*)$/m;
  $nblocks++;

  my (%seen, %pc);
  for my $pno ($w, $b =~ /^WBF_DEPRECATED (\d+)$/mg)
  {
    for my $r (page_rows($pno))
    {
      next if $seen{$r->[0] . '|' . ($r->[1] // '-')}++;
      $nrows++;
      my $q = $r->[1];
      if (! defined $q) { $nolink++; next }
      my $m = $main{$q};
      if (! defined $m) { $unknown{$q}++; next }
      if ($m == $w) { $self++; next }
      $pc{$m}++;
    }
  }

  my @lines = %pc ? partner_lines(\%pc) : ();
  if ($MERGE)
  {
    my $ins = join '', map { "$_\n" } @lines;
    $b =~ s/\n+\z/\n/;
    $b =~ s/^WBF_PARTNERS .*\n/\0\n/m;
    $b =~ s/^WBF_PARTNERS .*\n//mg;
    $b =~ s/\0\n/$ins/ or
      $b =~ s/^(?=WBF_CAPS_|WBF_TEAMS )/$ins/m or
      $b .= $ins;
    print $out "$b\n";
  }
  next unless @lines;
  $nwith++;
  $nentries += keys %pc;
  $nlines += @lines;
  $nl{scalar @lines}++;
  print $out "WBF $w | $name\n", map({ "$_\n" } @lines), "\n"
    unless $MERGE;
}
close $out;

my $skipped = 0;
$skipped += $_ for values %EXCEPT;
print "$nblocks blocks, $nwith with partners: $nentries partners, " .
  "$nlines WBF_PARTNERS lines\n";
print "  $nl{$_} with $_ line", ($_ == 1 ? '' : 's'), "\n"
  for sort { $a <=> $b } keys %nl;
print "$nrows pairs rows: $nolink without a partner link, $self with " .
  "the player's own number, " . scalar(keys %unknown) .
  " partner numbers not in wbf.txt\n";
print "  not in wbf.txt: $_\n" for sort { $a <=> $b } keys %unknown;
# The team rows among the exceptions are not read here, so unmatched
# exceptions are not reported (wbf_active.pl does that).
print "$skipped pairs rows skipped by tournament_exceptions.txt\n";
print "$dropped partner links dropped as the partner's row is skipped\n";
