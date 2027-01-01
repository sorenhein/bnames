#!/usr/bin/perl
# Split the Jamaica list (a 2011 manual) into index, First, Last and a
# guessed Gender.
# Usage: perl jamaica_split.pl players.txt out.txt
# In:  first_last
# Out: index|First|Last|Gender
# Repeated names are dropped (the first is kept).  The index is the
# order of the list.  Last = last word, First = the rest, except for
# the two-word surnames in %SPLIT.  Gender by hand from the given
# name (%FEMALE), else M.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

my %SPLIT = (
  'Lynford Tai Hue' => ['Lynford', 'Tai Hue'],
  'Wayne Chai Chong' => ['Wayne', 'Chai Chong'],
);

my %FEMALE = map { $_ => 1 } qw(Betty Carmen Carol Judy Lynette Marlene
  Michiko Monica Norma Rosie Shirley Ulla Valerie);

my ($in, $out) = @ARGV;
die "Usage: $0 players.txt out.txt\n" unless defined $out;
open my $fi, '<', $in or die "$in: $!\n";
open my $fo, '>', $out or die "$out: $!\n";

my (%seen, $index);
while (my $name = <$fi>) {
  chomp $name;
  $name =~ s/^\s+|\s+$//g;
  next if $name eq '';
  if ($seen{$name}++) {
    warn "Repeated, dropped: $name\n";
    next;
  }
  my ($first, $last);
  if ($SPLIT{$name}) { ($first, $last) = @{$SPLIT{$name}} }
  else {
    my @w = split ' ', $name;
    $last = pop @w;
    $first = join ' ', @w;
  }
  my ($given) = split ' ', $first;
  my $g = $FEMALE{$given} ? 'F' : 'M';
  print $fo join('|', ++$index, $first, $last, $g), "\n";
}
