# Switzerland: add and guess Gender.
# Usage: perl switzerland_split.pl players.txt wbf.txt out.txt flags.txt
# In:  ID|last|first|MP_total|MP_red|MP_green|MP_intl|MP_expert|series
# Out: ID|Last|First|Gender|MP_total|MP_red|MP_green|MP_intl|MP_expert|
#      series
# Gender: the Swiss WBF player of the same name, by hand, a list of
# given names that are both (Andrea, Dominique), WBF votes on the given
# name.
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($in, $wbf, $out, $flags) = @ARGV;
die "usage\n" unless $flags;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Genders by hand (ID => M/F).
my %MANUAL = (qw(3907 M 9792 F 10107 F));

# Name fixes (ID => [last, first]).
my %FIX = (
  2277 => ['Schenker', 'Lisbeth'],                 # c/o S. Zwingenberger
  2313 => ['Schnyder von Wartensee', 'Rodica'],    # v.Wartensee
  648  => ['de Mont', 'Anne-Marie'],               # DE Mont
  8831 => ['Caroni', 'Mirella'],                   # Dr. Mirella
  109  => ['Balanescu', 'Alexandre E.'],           # Alexandre-E.
  1232 => ['Heller', 'M. T.'],                     # M.-Th.
  11007 => ["Van't Dack", 'Jozef']);               # Van`t Dack

# Guesses for given names that are both, flagged for a look. Andrea,
# Gabriele and Nicola are men in Ticino and Graubuenden, women north of
# the Alps; Claude and Toni men; Simone and Gaby women.
my %GUESS = (qw(
  10107 M 10131 M 10323 M 10332 F 10350 M 10429 M 10478 M 10884 F
  10965 M 11048 F 1232 F 1565 M 1602 M 1831 M 1848 M 2316 F 2326 M
  2398 M 2424 M 2486 F 3510 M 3700 M 385 F 3907 F 4082 M 4159 F
  455 M 5018 F 5029 M 5040 F 5042 F 5180 F 5271 M 5900 F 594 M
  5978 F 6281 F 6358 F 6735 F 7104 F 7110 F 7160 F 7251 M 7314 F
  736 F 7497 F 7935 M 7966 F 7976 M 8014 F 8047 M 830 F 8457 F
  8587 M 8728 M 8747 M 8932 F 9161 M 9229 F 9320 M 9358 F 9409 F
  9792 M 9897 M 9964 F));

# Given names for both men and women in Switzerland: never by WBF votes.
my %BOTH = map { $_ => 1 } qw(andrea dominique claude camille simone
  gabriele daniele nicola toni gaby kim robin jo alix maxime sasha
  sascha);

# Given names that WBF votes may get wrong (accents tell them apart).
my %SURE = (qw(rene M renee F rené M renée F michel M michèle F
  michele F pascal M pascale F daniel M danièle F danielle F
  gabriel M gabrielle F joël M joëlle F noël M noëlle F
  marie F jean M
  rosmarie F marlise F margrit F regula F marlyse F käthi F theres F
  franziska F evi F prisca F mägi F jeannette F hanni F annamarie F
  zeina F yonat F wendela F waltraut F vreny F vanina F ursi F tessa F
  sylvette F sybille F sina F sibylle F samar F rosina F rosette F
  pierangela F olgi F niranjala F nicolette F nelunika F natascha F
  miria F mehregan F meggi F maruchi F marlys F marlis F mariuccia F
  mariska F marinke F marilène F marigna F margareth F marga F marcienne
  F marceline F luzia F ludivina F lotti F lissie F lilianne F lyne F
  kirsti F kirti F jilda F jasna F jadranka F isla F irmentraud F haia F
  gret F giancarla F gerrie F fridy F eveline F enny F elvire F elfi F
  elayne F edwige F edita F doralice F dietgard F derja F daca F
  cristine F cora-marina F christl F christin F christie F cati F
  blandina F betsie F berthe F bastiana F augusta F armida F arianne F
  annlies F annerös F annelyse F annegret F annagret F andreana F
  afsaneh F adine F adina F adelaide F christof M willi M ruedi M
  hansueli M hansruedi M wolfhart M ueli M sigismond M sebastiaan M reto
  M philibert M parviz M othmar M nessim M necdet M nebojsa M natalino M
  nasser M maurilio M martino M majid M macies M lorenz M isaak M gyuri
  M fredi M ermanno M eliano M dölf M dolf M dimiter M darioush M césar
  M benedetto M athinodoros M aspi M ashis M anselme M andri M alois M
  alajos M adelio M adelbert M adel M));

my (%wvote, %wname);
{
  open my $fw, '<', $wbf or die; local $/ = '';
  while (my $b = <$fw>)
  {
    my ($n) = $b =~ /^NAME (.+)$/m or next;
    my ($g) = $b =~ /^GENDER ([MF])$/m or next;
    $wvote{plain((split /[\s\-]/, $n)[0])}{$g}++;
    push @{$wname{plain($n)}}, $g
      if $b =~ /^COUNTRY(?:_DEPRECATED)? Switzerland$/m;
  }
}

my (@flag, %n);
open my $fi, '<', $in or die;
open my $fo, '>', $out or die;
while (<$fi>)
{
  chomp; s/\r$//;
  my ($id, $last, $first, @mp) = split /\|/, $_, -1;
  ($last, $first) = @{$FIX{$id}} if $FIX{$id};
  my $g0 = (split /[\s\-]/, $first)[0] // '';
  my $u = $wvote{plain($g0)} // {};
  my ($m, $f) = ($u->{M} // 0, $u->{F} // 0);
  my $wp = $wname{plain("$first $last")};
  my ($gender, $why) = ('?', "WBF M=$m F=$f");
  if ($MANUAL{$id}) { ($gender, $why) = ($MANUAL{$id}, 'by hand') }
  elsif ($wp && !grep { $_ ne $wp->[0] } @$wp)
    { ($gender, $why) = ($wp->[0], 'Swiss WBF player') }
  elsif ($BOTH{plain($g0)}) { $why = "both; WBF M=$m F=$f" }
  elsif ($SURE{lc $g0} // $SURE{plain($g0)})
    { ($gender, $why) = ($SURE{lc $g0} // $SURE{plain($g0)}, 'name list') }
  elsif ($m + $f >= 1 && ($m >= 4 * $f || $f >= 4 * $m))
    { ($gender, $why) = ($m > $f ? 'M' : 'F', "WBF M=$m F=$f") }
  if ($gender eq '?' && $GUESS{$id})
  {
    $gender = $GUESS{$id};
    push @flag, "GUESS  $id | $first $last | $gender ($why)";
  }
  push @flag, "GENDER $id | $first $last | ? ($why)" if $gender eq '?';
  push @flag, "CHECK  $id | $first $last | $gender ($why)"
    if $why =~ /^WBF/ && $m && $f && ($m < 8 * $f && $f < 8 * $m);
  $n{$gender}++;
  print $fo join('|', $id, $last, $first, $gender, @mp), "\n";
}
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print "$_ $n{$_}\n" for sort keys %n;
