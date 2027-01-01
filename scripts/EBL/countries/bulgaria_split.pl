#!/usr/bin/perl
# Split the Bulgarian list into First, Last and a guessed Gender.
# Usage: perl bulgaria_split.pl players.txt out.txt
# In:  ID|ID_link|first_last|MP_national|MP_regional|rating_club|rating
# Out: ID|ID_link|First|Last|Gender|MP_national|MP_regional|
#      rating_club|rating
# The source mixes Cyrillic Е/е into Latin names; they become E/e.
# Last = last word, First = the rest.  Gender: a female given name
# or patronymic (-ova/-eva) gives F, a male patronymic M; else the
# surname ending (-ova/-eva/-ska/-ina F, -ov/-ev/-ski/-in M); else M.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

my %FIX = ('Yani tsa' => 'Yanitsa');
my %FEMALE = map { $_ => 1 } qw(Jessica Simona Elena Valentina Irina
  Ivayla Margarita Lilyana Yanitsa);

my ($in, $out) = @ARGV;
die "Usage: $0 players.txt out.txt\n" unless defined $out;
open my $fi, '<', $in or die "$in: $!\n";
open my $fo, '>', $out or die "$out: $!\n";

while (my $line = <$fi>) {
  chomp $line;
  $line =~ tr/Ее/Ee/;
  my @f = split /\|/, $line, -1;
  my $name = $f[2];
  $name =~ s/\Q$_\E/$FIX{$_}/ for keys %FIX;
  my @w = split ' ', $name;
  my $last = pop @w;
  my $first = join ' ', @w;
  my $given = $w[0] // '';
  my $mid = @w > 1 ? $w[-1] : '';
  my $g;
  if ($FEMALE{$given} || $mid =~ /(ova|eva)$/) { $g = 'F' }
  elsif ($mid =~ /(ov|ev)$/) { $g = 'M' }
  elsif ($last =~ /(ova|eva|ska|ina)(-.*)?$/) { $g = 'F' }
  elsif ($last =~ /(ov|ev|ski|in)$/) { $g = 'M' }
  elsif ($FEMALE{$given}) { $g = 'F' }
  else { $g = 'M' }
  my $sg = $last =~ /(ova|eva|ska|ina)(-.*)?$/ ? 'F' :
    $last =~ /(ov|ev|ski|in)$/ ? 'M' : '';
  warn "CHECK $f[0] $name: $g, but surname says $sg\n"
    if $sg ne '' && $sg ne $g;
  print $fo join('|', @f[0, 1], $first, $last, $g, @f[3 .. 6]), "\n";
}
