# Finland: split last_comma_first into Last|First and guess Gender.
# Usage: perl finland_split.pl players.txt wbf.txt out.txt flags.txt
# In:  ID|Last, First|club|MP_sum|MP_year|handicap
# Out: ID|Last|First|Gender|club|MP_sum|MP_year|handicap
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
my ($in, $wbf, $out, $flags) = @ARGV;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Genders by hand (ID => M/F).
my %MANUAL = (qw());
# Finnish given names that WBF does not know or gets wrong.
my %FIN_F = map { plain($_) => 1 } qw(Kaija Martta Pirjo Vuokko Hilkka
  Aivi Vilma Seija Päivi Riitta Memme Varpu Virpi Anneli Marjatta
  Hellevi Maijaliisa Sirkkaliisa Aulikki Saara Jonna Riikka Karoliina
  Mervi Niina Tarja Christel Margar Kirsti Sirpa Maiju Minna Maarit
  Kaarina Oili Terhi Carita Reetta Katy Taina Katri Eila Arja Soili
  Sirkka Virve Enni Marjut Margolit Nuppu Maikki Tytti Heli Hillevi
  Benita Maila Auli Iiris Annamari Kristiina Aino Ingalisa Reija Pepita
  Silja Sussi Aura Motoko Mikaela Sirkku Jaana Hannele Senja Terttu
  Eira Salme Eivor Sanelma Marjo);
my %FIN_M = map { plain($_) => 1 } qw(Esko Tapani Reijo Sulo Tuomo
  Roope Arto Risto Ensio Aimo Hannu Kaarlo Joni Tommi Manu Kimmo
  Velipekka Reko Petteri Oula Aulis Lassi Perttu Tuomas Yrjö Jarkko
  Rauno Tauno Ilmari Asko Styrbjörn Ilmo Geo Teuvo Åge Veksi Kustaa
  Aku Tarmo Simo Jere Gösta Bosse Eino Teppo Pyry Unto Taisto Kosti
  Teemu Folke Artturi Onni Ahti Kunto Ville Iiro Sotirios Holger Erkka
  Veijo Hemo Roni);

my %wvote;
{
  open my $fw, '<', $wbf or die; local $/ = '';
  while (my $b = <$fw>)
  {
    my ($n) = $b =~ /^NAME (\S+)/m or next;
    my ($g) = $b =~ /^GENDER ([MF])$/m or next;
    $wvote{plain($n)}{$g}++;
  }
}

my (@flag, %n);
open my $fi, '<', $in or die;
open my $fo, '>', $out or die;
while (<$fi>)
{
  s/^\x{FEFF}//;
  chomp; s/\r$//;
  my ($id, $name, @rest) = split /\|/, $_, -1;
  my ($last, $first) = $name =~ /^(.*?), (.*)$/
    or die "line $.: $name\n";
  $first =~ s/(?<= )(\p{Lu})(?= |$)/$1./g;   # Kaj G -> Kaj G.
  my $g0 = plain((split /[\s\-]/, $first)[0] // '');
  my $u = $wvote{$g0} // {};
  my ($m, $f) = ($u->{M} // 0, $u->{F} // 0);
  my ($gender, $why) = ('?', "WBF M=$m F=$f");
  if ($FIN_F{$g0}) { ($gender, $why) = ('F', 'Finnish name') }
  elsif ($FIN_M{$g0}) { ($gender, $why) = ('M', 'Finnish name') }
  elsif ($m + $f >= 1 && ($m >= 3 * $f || $f >= 3 * $m))
  {
    $gender = $m > $f ? 'M' : 'F';
    push @flag, "WEAK   $id | $first $last | $gender ($why)"
      if $m + $f < 3;
  }
  ($gender, $why) = ($MANUAL{$id}, 'by hand') if $MANUAL{$id};
  push @flag, "GENDER $id | $first $last | ? ($why)" if $gender eq '?';
  $n{$gender}++;
  print $fo join('|', $id, $last, $first, $gender, @rest), "\n";
}
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print "$_ $n{$_}\n" for sort keys %n;
