#!/usr/bin/perl
# Split the New Zealand list into First, Last and a guessed Gender, and
# add the total points.
# Usage: perl new_zealand_split.pl players.txt wbf.txt out.txt flags.txt
# In:  ID|first_last|club|region|MP_A|MP_B|MP_C
# Out: ID|First|Last|Gender|club|region|MP_A|MP_B|MP_C|MP_total
#
# MP_total = A + B + C/100.  NZ Bridge converts 100 C points into one
# B point (so C is always below 100), never B into A, and its ranks
# count A and B one for one (Grand Master: 1000 A+B, 500 of them A).
#
# Names.  About half the list (Archive Club) is in capitals: those
# names are written as Title Case, with Mc, Mac and O' kept.  A bare
# initial gets a dot.  Last = the last word, with particles before it
# (van, de, Le, Ah, ...).  A one-word name is a surname, with "-" as
# the given name.  Notes in the name ("MO TRN 29554 12/6/13 SCHOFIELD",
# "NAN Refer to 31390 JELLIE") are taken out; the flags file lists
# them with the ID they point to.
#
# Rows whose name is "be reused" (a freed ID) are left out.  A title
# in the name (MRS ANN DE) gives the gender and is dropped.
#
# Gender, in order:
#   the title (Mr M; Mrs, Ms, Miss F);
#   the WBF player with the same NBO NZL number, if the surname agrees;
#   %FEMALE, %MALE, %UNSURE (English forms, and names that the WBF
#     reads the other way for an English-speaking country: Jan, Jean);
#   the WBF votes for the first given name (80% or more one way);
#   a female ending (-a, -ine, -elle, -ette, -lyn, -lene, -een, -ene);
#   else '?'.  The flags file lists the '?' names by count.

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

# Names fixed by hand: the source name, then the one to use.
my %FIX = (
  'BARBARA ANDERS0N' => 'BARBARA ANDERSON',
  '1an Banfield' => 'Ian Banfield',
  'LEXIETRN 44313 21 OCT 15 HAYDEN' => 'LEXIE TRN 44313 21 OCT 15 HAYDEN',
);

my %PARTICLE = map { $_ => 1 } qw(van Van VAN de De DE der Der DER den
  Den DEN le Le LE la La LA du Du DU von Von VON di Di DI da Da DA
  Ah AH Aw AW Te TE St ST);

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
  Verna Vickie Caitlin Carleen Catriona Chrissy Crystal
  Dawne Dell Denice Diann Effie Eris Ethne Flo Francie Gerri Glenise
  Glynnis Gwyneth Jeanie Jenelle Jennette Jilly Keri
  Lainie Lani Lexie Lorrie Lyndel Lynley Madonna Mairi Marjory
  Maz Merren Merrie Merrilyn Nikki Olwen Philomena
  Polly Rosalyn Roseanne Sallie Shauna Sherrill Stacey Trisha Valmai
  Adrianne Aletta Alexa Alexia Alix Agi
  Raewyn Olive Peg Phyl Linley Wyn Glennis Maisie Madge Winifred Olwyn
  Avis Brigit Caryl Dorrie Margery Mary-Anne Alyson Averil Hayley
  Hillary Lyndsay Bunty Lyndsey Myrtle Trixie Tui Becky Delwyn Edie
  Gwenyth Kiri Nessie Ngaere Phyll Pru Shelly Sheryn Ainslie Ashleigh
  Beulah Briar Elle Jeune Kirstie Lil Midge Pixie Sadie Sheree Sheryll
  Vikki Winsome Athalie Bets Biddy Chantel Cicely Debs Deryn Glad Haley
  Honor Jeni Jewel Keryn Kristen Lianne Lucille Mae Mary-Ann Maryke
  Mhairi Neroli Poppy Sherryl Alayne Aldyth Ann-Maree Ans Bessie Bet
  Bindy Binnie Bubbles Bunny Carly Caron Charmain Christabel Christel
  Clair
);
my %MALE = map { $_ => 1 } qw(
  Rodney Warwick Des Len Darryl Norm Barrie Martyn Terry Warren Noel
  Claude Laurence
  Leith Reg Jock Lachlan Vic Alastair Campbell Col Glynn Alister Austin
  Brenton Byron Elwyn Hilton Miles Rohan Bevan Gavan Jeffery Lyndon
  Maxwell Neal Nev Russel Vere Atul Nilesh Gray
  Merv Bryce Alwyn Logan Cam Roderick Clem Ewan Rodger Rupert Vaughan
  Athol Earl Ewen Lyall Royce Stu Syd Chas Clarence Clinton Dougal Euan
  Mason Neale Ned Ollie Ritchie Wade Wallace Willie Alasdair Albie Ant
  Arch Bede Clarry Derick Deryck
);
my %UNSURE = map { $_ => 1 } qw(
  Kerry Robin Lee Leslie Bernie Ashley Dominique Chris
  Laurie Lindsay Leigh Dale Alex Sam Lou
  Lin Nan Li Dallas Shayne Frankie Morgan Ping Adi Kendall Kerin Maxi
  Rama Raji Rikki Stevie Sunny Sydney Wynne Hong Ash
  Ainsley Casey Courtney Deane Eden Lane Min Norrie Cec Dayle Darcy
);

my %TITLE = (Mr => 'M', Mrs => 'F', Ms => 'F', Miss => 'F');

my $MONTH = qr/(?:Jan|Feb|Mar|Apr|May|Jun|June|Jul|July|Aug|Sep|Sept|Oct|
  Nov|Dec)/xi;

my ($in, $wbf, $out, $flags) = @ARGV;
die "Usage: $0 players.txt wbf.txt out.txt flags.txt\n"
  unless defined $flags;

# The WBF file: votes per first given name, and NZL numbers.
my (%vote, %nzl);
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
    while ($b =~ /^NBO NZL(\d+)$/mg) {
      push @{$nzl{$1 + 0}}, [$g, lc($surname // '')];
    }
  }
}

# Title Case for a word in capitals: McSPADDEN -> McSpadden, O'BRIEN ->
# O'Brien, GORDON-GLASSFORD -> Gordon-Glassford.
sub title_word {
  my ($w) = @_;
  return $w unless $w eq uc $w && $w =~ /\p{Lu}\p{Lu}/;
  my $t = join '-', map { ucfirst lc } split /-/, $w, -1;
  $t =~ s/^(O')(\p{Ll})/$1\u$2/;
  $t =~ s/^(Mc)(\p{Ll})/$1\u$2/;
  return $t;
}

open my $fi, '<', $in or die "$in: $!\n";
open my $fo, '>', $out or die "$out: $!\n";
my (%unsure, %how, @notes);
while (my $line = <$fi>) {
  chomp $line;
  my ($id, $name, $club, $region, $a, $b, $c) = split /\|/, $line, -1;
  $name = $FIX{$name} // $name;
  $name =~ s/\x{2019}/'/g;
  if ($name =~ /^be reused$/i) {
    push @notes, "$id | $name | left out";
    next;
  }

  # A note: TRN/USE/REFER TO and an ID, or a bare ID, and a date.
  if ($name =~ /\d/) {
    my ($to) = $name =~ /(\d{3,})/;
    my $was = $name;
    $name =~ s/\((?:[^()]*\d[^()]*)\)//g;
    $name =~ s/\b(?:TRN|USE|REFER)\b(?:\s+TO\b)?//gi;
    $name =~ s/TRN(?=\d)//gi;
    $name =~ s/\b\d{1,2}\s+$MONTH\b//g;
    $name =~ s/\b$MONTH\s+\d{2,4}\b//g;
    $name =~ s/\b\d[\d\/ ]*\b//g;
    $name =~ s/(?:^|\s)-(?=\s|$)/ /g;
    $name =~ s/-(?=\s|$)//g;
    $name =~ s/\s+/ /g;
    $name =~ s/^ | $//g;
    push @notes, "$id | $was | -> $name | points to " . ($to // '?');
  }

  my @w = map { title_word($_) } split ' ', $name;
  my $title = '';
  if (@w > 1 && $TITLE{$w[0]}) { $title = shift @w }
  s/^(\p{Lu})$/$1./ for @w;
  my ($first, $last);
  if (@w == 1) { ($first, $last) = ('-', $w[0]) }
  else {
    my $k = $#w;
    $k-- while $k > 1 && $PARTICLE{$w[$k - 1]};
    $last = join ' ', @w[$k .. $#w];
    $first = join ' ', @w[0 .. $k - 1];
  }

  my ($given) = grep { !/^\p{Lu}\.$/ && $_ ne '-' } split ' ', $first;
  $given //= '';
  my ($g, $how);
  if ($title) { ($g, $how) = ($TITLE{$title}, 'title') }
  if (!$g && $nzl{$id + 0}) {
    for my $x (@{$nzl{$id + 0}}) {
      my $ws = $x->[1]; $ws =~ s/[^a-z]//g;
      my $ls = lc $last; $ls =~ s/[^a-z]//g;
      if ($ws eq $ls) { ($g, $how) = ($x->[0], 'wbf number'); last }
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

  my $total = sprintf '%.2f', $a + $b + $c / 100;
  print $fo join('|', $id, $first, $last, $g, $club, $region, $a, $b, $c,
    $total), "\n";
}

open my $fl, '>', $flags or die "$flags: $!\n";
print $fl "# Notes taken out of the name: ID | source | name | target\n";
print $fl "$_\n" for @notes;
print $fl "# How the gender was found\n";
print $fl "$_ $how{$_}\n" for sort keys %how;
print $fl "# Given names left '?' (none of the above), by count\n";
for my $n (sort { $unsure{$b} <=> $unsure{$a} || $a cmp $b }
    keys %unsure) {
  print $fl "$unsure{$n} $n\n";
}
