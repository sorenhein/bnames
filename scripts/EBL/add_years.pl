#!/usr/bin/perl
# Add the BIRTH_EXACT/DEATH_EXACT/DECEASED tags of wbf_years.txt to wbf.txt.
use strict; use warnings;
my ($years, $wbf, $out) = @ARGV;
open my $y, '<', $years or die;
my @todo;
while (<$y>) {
  next unless /^(\d+)\s+(.*?) \| (.*?)(?: \[page \d+\])?\s*$/;
  push @todo, [$1, $2, [split /, /, $3]];
}
local $/ = "";
open my $w, '<', $wbf or die; my @blocks = <$w>; close $w;
my %idx;
for my $i (0..$#blocks) {
  $idx{$1} = $i while $blocks[$i] =~ /^WBF(?:_DEPRECATED|_DELETED)? (\d+)$/mg;
}
my ($added, $same, @flags) = (0, 0);
for my $t (@todo) {
  my ($n, $name, $tags) = @$t;
  my $i = $idx{$n};
  unless (defined $i) { push @flags, "$n $name: no block"; next }
  my ($bn) = $blocks[$i] =~ /^NAME (.*)$/m;
  push @flags, "$n: name '$name' is now '$bn'" if $bn ne $name;
  my @new;
  for my $tag (@$tags) {
    my ($k, $v) = split / /, $tag;
    if ($blocks[$i] =~ /^$k (\S+)$/m) {
      if ($1 eq $v) { $same++ } else { push @flags, "$n $bn: has $k $1, page $v (kept)" }
      next;
    }
    push @new, $tag;
  }
  next unless @new;
  my $ins = join '', map { "$_\n" } @new;
  $blocks[$i] =~ s/^(NAME .*\n(?:(?:BIRTH_EXACT|DEATH_EXACT|DECEASED) .*\n)*)/$1$ins/ or die;
  $added += @new;
}
open my $o, '>', $out or die; print $o @blocks; close $o;
print scalar(@todo), " lines, $added tags added, $same already there\n";
print "$_\n" for @flags;
