#!/usr/bin/perl
# Merge wbf2.txt into wbf.txt in WBF order, applying merge_plan.txt.
use strict; use warnings;
my ($f1, $f2, $out) = @ARGV;
local $/ = "";
my %blk;
sub add { my ($b, $src) = @_; $b =~ s/\n+\z/\n/;
  my ($w) = $b =~ /^WBF (\d+)$/m or die "no WBF: $b";
  die "duplicate WBF $w ($src)\n" if exists $blk{$w}; $blk{$w} = $b }
open my $ha, '<', $f1 or die; while (<$ha>) { add($_, $f1) } close $ha;
# Plan 1: old blocks deprecated into new players.
for my $w (222034, 20288) { delete $blk{$w} or die "no $w" }
# Plan 2 and 2a: WBF_DEPRECATED added after the WBF line.
for ([168638, 233278], [41380, 41383]) {
  my ($w, $d) = @$_;
  my $head = qr/^(WBF $w\n(?:WBF_(?:DEPRECATED|DELETED) \d+\n)*)/m;
  $blk{$w} =~ s/$head/$1WBF_DEPRECATED $d\n/ or die "no $w";
}
# Plan 2a: 231876 becomes the main number of the HARRIS block.
my $h = delete $blk{17425};
$h =~ s/^WBF 17425$/WBF 231876/m or die;
$h =~ s/^WBF_DEPRECATED 231876$/WBF_DEPRECATED 17425/m or die;
$blk{231876} = $h;
open my $hb, '<', $f2 or die; while (<$hb>) { add($_, $f2) } close $hb;
open my $o, '>', $out or die;
print $o join("\n", map { $blk{$_} } sort { $a <=> $b } keys %blk), "\n";
close $o;
print scalar(keys %blk), " blocks\n";
