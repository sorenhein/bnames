#!/usr/bin/perl
# Add a guessed Gender to the Australian list.
# Usage: perl australia_split.pl players.txt wbf.txt out.txt flags.txt
# In:  ID_club|ID|last|first|category|MP_sum
# Out: ID_club|ID|Last|First|Gender|category|MP_sum
# A title in the given name (Mr C) gives the gender and is dropped,
# as the program's titles are academic ones; a bare initial gets a
# dot (Colleen M.).  Thousands commas in MP_sum go.
# Gender, in order:
#   the title (Mr M; Mrs, Ms, Miss F);
#   the WBF player with the same NBO AUS number, if the surname agrees;
#   %FEMALE, %MALE, %UNSURE (Australian forms and names that the WBF,
#     with many non-English players, reads the other way: Jan, Jean);
#   the WBF votes for the first given name (80% or more one way);
#   a female ending (-a, -ine, -elle, -ette, -lyn, -lene, -een, -ene);
#   else '?'.  The flags file lists the '?' names by count.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

my %FEMALE = map { $_ => 1 } qw(
  Trish Kerrie Bev Marg Kaye Ros Deb Maree Lynette Bronwyn Prue Glenda
  Jen Roslyn Lindy Leanne Jennie Narelle Glenys Nola Mandy Pip Suzie
  Janelle Rae Rosalie Gina Dot Annabel Jann Cathie Cath Coral Philippa
  Sheryl Cherie Noelene Tess Glenice Valda Gwenda Lyndall Kym Bernice
  Deidre Nerida Freda Laraine Edwina Desley Mardi Josie Lenore Melinda
  Deanne Angie Jodie Raelene Tessa Jeannette Moya Loraine Kirsty Mavis
  Nicki Ngaire
  Pat Di Kim Michele Toni Andrea Marian Nicola Simone Camille Jan Jean
  Jo Lyn Lynn Gail Carol Marion Jude Gay Nicky
  Noela Bobbie Cherry Collette Del Dulcie Gael Georgie Karyn Marge Myra
  Pippa Prudence Tammy Barbie Candy Chrissie Delma Denyse Dinah Gaynor
  Jacki Katy Lorelle Marj Maryann Merilyn Merran Merryl Moyra Nettie
  Rhondda Ro Robyne Rochelle Rosanne Steph Teena Bec Brigid Brooke
  Cheryle Cilla Coleen Delys Elsie Elspeth Gae Jacinta Janene Kaylene
  Kerryn Larraine Laurel Madeline Marnie Marylou Melva Millie Mim
  Nancye Petronella Phillipa Robina Roma Rona Ronda Sal Sharron Suellen
  Verna Vickie Anne-Maree Caitlin Carleen Catriona Chrissy Crystal
  Dawne Dell Denice Diann Effie Eris Ethne Flo Francie Gerri Glenise
  Glynnis Gwyneth Jeanie Jenelle Jennette Jilly Julie-Ann Kayoko Keri
  Lainie Lani Lexie Lorrie Lyndel Lynley Madonna Mairi Marjory
  Mary-Anne Mary-Jane Maz Merren Merrie Merrilyn Nikki Olwen Philomena
  Polly Rosalyn Roseanne Sallie Shauna Sherrill Stacey Trisha Valmai
  Adrianne Aletta Alexa Alexia Alix Agi
);
my %MALE = map { $_ => 1 } qw(
  Rodney Warwick Des Len Darryl Norm Barrie Martyn Terry Warren Noel
  Claude Laurence
  Leith Reg Jock Lachlan Vic Alastair Campbell Col Glynn Alister Austin
  Brenton Byron Elwyn Hilton Miles Rohan Bevan Gavan Jeffery Lyndon
  Maxwell Neal Nev Russel Vere Atul Nilesh Gray
);
my %UNSURE = map { $_ => 1 } qw(
  Kerry Robin Lee Leslie Bernie Ashley Dominique Chris
  Laurie Lindsay Leigh Dale Alex Sam Lou
  Lin Nan Li Dallas Shayne Frankie Morgan Ping Adi Kendall Kerin Maxi
  Rama Raji Rikki Stevie Sunny Sydney Wynne Hong Ash
);

my %TITLE = (Mr => 'M', Mrs => 'F', Ms => 'F', Miss => 'F');

my ($in, $wbf, $out, $flags) = @ARGV;
die "Usage: $0 players.txt wbf.txt out.txt flags.txt\n"
  unless defined $flags;

# The WBF file: votes per first given name, and AUS numbers.
my (%vote, %aus);
{
  local $/ = '';
  open my $fw, '<', $wbf or die "$wbf: $!\n";
  while (my $b = <$fw>) {
    my ($name) = $b =~ /^NAME (.*)$/m;
    my ($g) = $b =~ /^GENDER ([MF])$/m;
    next unless defined $name && defined $g;
    my ($given) = split ' ', $name;
    $vote{$given}{$g}++ if $given =~ /^\p{Lu}\p{Ll}/;
    my ($surname) = $name =~ /((?:\p{Lu}[\p{Lu}'\- ]*)+)$/;
    while ($b =~ /^NBO AUS(\d+)$/mg) {
      push @{$aus{$1 + 0}}, [$g, lc($surname // '')];
    }
  }
}

open my $fi, '<', $in or die "$in: $!\n";
open my $fo, '>', $out or die "$out: $!\n";
my (%unsure, %how);
while (my $line = <$fi>) {
  chomp $line;
  my @f = split /\|/, $line, -1;
  my ($club, $id, $last, $first, $cat, $mp) = @f;
  my $title = '';
  if ($first =~ s/^(Mr|Mrs|Ms|Miss)\.?(?:\s+|$)//) { $title = $1 }
  $first =~ s/(?<!\S)(\p{Lu})(?=\s|$)/$1./g;
  $mp =~ s/,//g;

  my ($given) = split ' ', $first;
  $given //= '';
  my ($g, $how);
  if ($title) { ($g, $how) = ($TITLE{$title}, 'title') }
  if (!$g && $aus{$id + 0}) {
    for my $w (@{$aus{$id + 0}}) {
      my $ws = $w->[1]; $ws =~ s/[^a-z]//g;
      my $ls = lc $last; $ls =~ s/[^a-z]//g;
      if ($ws eq $ls) { ($g, $how) = ($w->[0], 'wbf number'); last }
    }
  }
  if (!$g) {
    if ($FEMALE{$given}) { ($g, $how) = ('F', 'list') }
    elsif ($MALE{$given}) { ($g, $how) = ('M', 'list') }
    elsif ($UNSURE{$given}) { ($g, $how) = ('?', 'list') }
  }
  if (!$g && $vote{$given}) {
    my $m = $vote{$given}{M} // 0;
    my $fm = $vote{$given}{F} // 0;
    if ($fm >= 4 * $m) { ($g, $how) = ('F', 'votes') }
    elsif ($m >= 4 * $fm) { ($g, $how) = ('M', 'votes') }
  }
  if (!$g && $given =~ /(?:[^k]a|ine|elle|ette|lyn|lene|een|ene)$/) {
    ($g, $how) = ('F', 'ending');
  }
  if (!$g) {
    ($g, $how) = ('?', 'none');
    $unsure{$given}++;
  }
  $how{$how}++;
  print $fo join('|', $club, $id, $last, $first, $g, $cat, $mp), "\n";
}

open my $fl, '>', $flags or die "$flags: $!\n";
print $fl "# How the gender was found\n";
print $fl "$_ $how{$_}\n" for sort keys %how;
print $fl "# Given names left '?' (none of the above), by count\n";
for my $n (sort { $unsure{$b} <=> $unsure{$a} || $a cmp $b }
    keys %unsure) {
  print $fl "$unsure{$n} $n\n";
}
