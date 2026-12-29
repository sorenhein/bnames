#!/usr/bin/perl
# Tables of WBF number blocks for the master note.
# Args: allnums.txt fy_all.tsv tried.txt deprecated.txt
use strict;
use warnings;

my ($fall, $ffy, $ftried, $fdep) = @ARGV;
my (%real, %fy, %tried, %dep);
open my $f, '<', $fall or die; while (<$f>) { chomp; $real{$_} = 1 } close $f;
open $f, '<', $ffy or die;
while (<$f>) { chomp; my ($n, $y) = split /\t/; $fy{$n} = $y if $y ne '-' }
close $f;
open $f, '<', $ftried or die; while (<$f>) { chomp; $tried{$_} = 1 } close $f;
open $f, '<', $fdep or die; while (<$f>) { chomp; $dep{$_} = 1 } close $f;

my @nums = sort { $a <=> $b } keys %real;

sub pct
{
  my ($r, $p) = @_;
  return $r->[int($p * $#$r + 0.5)];
}

sub years
{
  my @y = sort { $a <=> $b } grep { defined } map { $fy{$_} } @_;
  return ('- - - -', 0) unless @y;
  my $s = (@y >= 5)
    ? sprintf("%d %d %d %d", $y[0], pct(\@y, 0.1), pct(\@y, 0.5), $y[-1])
    : sprintf("%d %s %s %d", $y[0], '.', ($y[int($#y / 2)]), $y[-1]);
  return ($s, scalar @y);
}

# Consecutive tried-and-empty numbers next to a number, going one way.
sub tested_run
{
  my ($from, $step, $limit) = @_;
  my $k = 0;
  my $n = $from + $step;
  while ($k < $limit && $tried{$n} && ! $real{$n})
  {
    $k++;
    $n += $step;
  }
  return $k;
}

# Era 1: sequential, up to 30727, per 1000.
print "ERA1\n";
for (my $b = 0; $b < 31000; $b += 1000)
{
  my $hi = ($b == 30000 ? 30727 : $b + 999);
  my $lo = ($b == 0 ? 1 : $b);
  my @in = grep { $_ >= $lo && $_ <= $hi } @nums;
  my $span = $hi - $lo + 1;
  my $ndep = grep { $dep{$_} } @in;
  my ($ys, $ny) = years(@in);
  my $holes = $span - @in;
  my $ht = grep { $tried{$_} && ! $real{$_} } ($lo .. $hi);
  printf "%6d-%-6d %4d %3.0f%% %4d %4d %4d %s\n",
    $lo, $hi, scalar @in, 100 * @in / $span, $holes, $ht, $ny, $ys;
}

# Era 2: runs above 30727, broken at gaps > 100.
print "ERA2\n";
my @runs;
my @cur;
for my $n (grep { $_ > 30727 && $_ < 240000 } @nums)
{
  if (@cur && $n - $cur[-1] > 100)
  {
    push @runs, [@cur];
    @cur = ();
  }
  push @cur, $n;
}
push @runs, [@cur] if @cur;

for my $i (0 .. $#runs)
{
  my $r = $runs[$i];
  my ($s, $e) = ($r->[0], $r->[-1]);
  my $n = @$r;
  my $span = $e - $s + 1;
  my $holes = $span - $n;
  my $ht = grep { $tried{$_} && ! $real{$_} } ($s .. $e);
  my ($ys, $ny) = years(@$r);
  my ($d, $ds, $mode) = ('-', '-', '-');
  if ($i > 0)
  {
    my $p = $runs[$i - 1];
    $d = $s - $p->[-1];
    $ds = $s - $p->[0];
    $mode = ($ds >= 998 && $ds <= 1002) ? 'A'
      : (($d >= 990 && $d <= 1000) ? 'B' : '?');
  }
  my $before = tested_run($s, -1, 999);
  my $after = tested_run($e, 1, 999);
  printf "%6d-%-6d %4d %4d %4d %5s %5s %1s %3d %3d %4d %s\n",
    $s, $e, $n, $holes, $ht, $d, $ds, $mode, $before, $after, $ny, $ys;
}

# Outliers above 240000.
print "OUT\n";
print join(' ', grep { $_ >= 240000 } @nums), "\n";
