# Estonia: drop the second (identical) category column, add the
# deceased players and guess Gender.
# Usage: perl estonia_split.pl players.txt wbf.txt dead.htm out.txt
#          flags.txt wbf_years.txt
# In:  players.txt: rank|last|first|category|MP_cum|category
#      dead.htm: the federation's list of deceased players
#      (PERENIMI|EESNIMI|SÜNDIS|SURI|KLUBI|ASUM|REG.NR|JÄRK|MP|KMP|
#      MÄRKUS), in windows-1252.
# Out: rank|Last|First|Gender|category|MP_cum|born|died|MP_dead
# The deceased come after the live players, with ranks 842 on, no
# category and their MP (0 if none).  A deceased player who is also
# in the points list (same name) is not repeated: the live row gets
# the years and the higher MP.  Their REG.NR is not kept as an ID,
# but it finds them in wbf.txt (NBO EST), as do their names among the
# WBF players of Estonia; those go to wbf_years.txt with the years to
# add to wbf.txt.
use strict; use warnings; use utf8; use open qw(:std :encoding(UTF-8));
use Unicode::Normalize qw(NFD);
use Encode qw(decode);
my ($in, $wbf, $dead, $out, $flags, $years) = @ARGV;
die "usage\n" unless $years;
sub plain { my $s = NFD(shift); $s =~ s/\p{Mn}//g; lc $s }

# Genders by hand (rank => M/F).
my %MANUAL = (qw(47 M 57 M 343 M 680 F 911 F));
# Estonian given names that WBF does not know.
my %EST_F = map { plain($_) => 1 } qw(Katre Liis Reet Marju Aina Enna
  Ljudmilla Ludmilla Aikki Kertu Lee-Ann Ene Liisbet Eike Meeli Marje
  Elvi Mairi Anu Annemari Riita Meida Evi Kadri Laivi Maie Elo Tiiu
  Aira Kadi Kersti Liina Mall Kristel-Liis Kristel Heli Meeri Ulve
  Riina Meelike Aasa Raini Valju Olinde Silvi Gerta Virve Maimu Hilja
  Asta Urve);
my %EST_M = map { plain($_) => 1 } qw(Allar Eino Margus Teet Eelar
  Heino Madis Ülo Avo Villu Aare Kaido Alo Sulev Lembo Päivo Aimur Ahti
  Ago Viido Marti Marken Raimond Raimund Tarvo Riho Valdur Eno-Gerrit
  Andrus Jago Voldemar Tarmo Silver-Maks Andrias Kaur Joosep Esko
  Meelik Haimar Aigar Iivo Valjo Jevgeni Ville Erbert Harro Arvi Orm
  Ormes Alik Kalju Kaljo Anti Olev Janno Vaido Kuno Ruudi Ekke Veiko
  Ülar Üllar Arved Janar Viljar Alari Uku Argo Uudo Kalev Elar Einart
  Egert Viljo Heigo Janek Valdor Aimar Elari Hardo Hardi Huko Peedu
  Velvo Heiki Jürgo Eerik Kuldev Leino Neeme Eberhard August Uve
  Lembitu Veljo Siim Henno-Gunnar Kulno Eisler Feliks Haljand Friedrich
  Henno Adu Henn Otu Varno Taevo Heinar Tavi Nordon Kuulo Alar Kuldar
  Laur-Anatoli Hirsch Hinno August-Friedrich Meinhard Lui Valdeko Valdek
  Hengo Peedo Illar);
# Dates fixed by hand ("Last First" => [born, died]).
my %DATES = ('Pari Mait' => ['03.09.1946', '11.10.2025']);

my (%wvote, %wnbo, %wname);
{
  open my $fw, '<', $wbf or die; local $/ = '';
  while (my $b = <$fw>)
  {
    my ($n) = $b =~ /^NAME (.+)$/m or next;
    my ($g) = $b =~ /^GENDER ([MF])$/m;
    $wvote{plain((split ' ', $n)[0])}{$g}++ if $g;
    $b =~ s/\n+$//;
    $wnbo{$1} = $b if $b =~ /^NBO EST(\d+)$/m;
    push @{$wname{plain($n)}}, $b if $b =~ /^COUNTRY Estonia$/m;
  }
}

my (@flag, %n, @rows, %byname);
open my $fi, '<', $in or die;
while (<$fi>)
{
  chomp;
  my ($rank, $last, $first, $cat, $mp, $cat2) = split /\|/, $_, -1;
  push @flag, "CAT    $rank | $cat vs $cat2" if $cat ne $cat2;
  $first .= "." if $first =~ /^\p{Lu}$/;   # R -> R.
  my $r = [$rank, $last, $first, $cat, $mp, '', ''];
  push @rows, $r;
  $byname{plain("$last $first")} = $r;
}

# The deceased.
my @wbfyears;
{
  open my $fd, '<:raw', $dead or die;
  local $/; my $s = decode('cp1252', <$fd>);
  my $rank = @rows;
  my %done;
  while ($s =~ m{<tr[^>]*>(.*?)</tr>}gsi)
  {
    my @c = map { my $x = $_; $x =~ s/<[^>]+>//g; $x =~ s/&nbsp;/ /g;
      $x =~ s/&amp;/&/g; $x =~ s/\s+/ /g; $x =~ s/^ | $//g; $x }
      $1 =~ m{<t[dh][^>]*>(.*?)</t[dh]>}gsi;
    next unless @c >= 9 && $c[0] ne '' && $c[0] ne 'PERENIMI';
    my ($last, $first, $born, $died, undef, undef, $reg, undef, $mp) = @c;
    $first =~ s/ \(.*?\)//;                # Hans (Ants) Ilmar
    ($born, $died) = @{$DATES{"$last $first"}} if $DATES{"$last $first"};
    my ($by) = $born =~ /(\d{4})$/; $by //= '';
    my ($dy) = $died =~ /(\d{4})$/; $dy //= '';
    $mp =~ s/,/./;
    $mp = '0.0' unless $mp =~ /^\d+(?:\.\d+)?$/;   # '' and —
    my $key = plain("$last $first");
    # The same person twice in the list (Raid Avo).
    next if $done{"$key|$by|$dy"}++;

    my $r;
    if (my $live = $byname{$key} // $byname{plain("$last $first") =~
        s/ä/a/gr})
    {
      $r = $live;
      if ($r->[6] ne '')
      {
        push @flag, "TWICE  $last $first | $by-$dy";
        $r = undef;
      }
      else
      {
        push @flag, "MERGED $r->[0] | $r->[2] $r->[1] $r->[4] | dead " .
          "$first $last $mp $by-$dy";
        if ($mp > $r->[4]) { @$r[1, 2, 4] = ($last, $first, $mp) }
        @$r[5, 6] = ($by, $dy);
      }
    }
    unless ($r)
    {
      $r = [++$rank, $last, $first, '', $mp, $by, $dy];
      push @rows, $r;
    }
    $byname{$key} //= $r;

    # The WBF player: by REG.NR, else by name among Estonians.
    my ($b, $how);
    if ($reg =~ /^\d+$/ && $wnbo{$reg}) { ($b, $how) = ($wnbo{$reg},
      "NBO EST$reg") }
    elsif ($wname{plain("$first $last")} &&
        @{$wname{plain("$first $last")}} == 1)
      { ($b, $how) = ($wname{plain("$first $last")}[0], 'name') }
    if ($b)
    {
      my ($w) = $b =~ /^WBF (\d+)$/m;
      my ($wn) = $b =~ /^NAME (.+)$/m;
      my @has = grep { /^(?:BIRTH_EXACT|DEATH_EXACT|DECEASED) / }
        split /\n/, $b;
      push @wbfyears, [$w, "WBF $w | $wn | rank $r->[0] $first $last" .
        " | by $how\n" .
        ($by ? "  BIRTH_EXACT $by\n" : '') .
        ($dy ? "  DEATH_EXACT $dy\n" : '') .
        (@has ? "  wbf.txt has: " . join(', ', @has) . "\n" : '')];
    }
  }
}

open my $fo, '>', $out or die;
for my $r (@rows)
{
  my ($rank, $last, $first, $cat, $mp, $by, $dy) = @$r;
  my $g0 = plain((split /[\s\-]/, $first)[0] // '');
  my $u = $wvote{$g0} // {};
  my ($m, $f) = ($u->{M} // 0, $u->{F} // 0);
  my $sur = plain($last);
  my ($gender, $why) = ('?', "WBF M=$m F=$f");
  if ($m + $f >= 1 && ($m >= 3 * $f || $f >= 3 * $m))
  {
    $gender = $m > $f ? 'M' : 'F';
    push @flag, "WEAK   $rank | $first $last | $gender ($why)"
      if $m + $f < 3;
  }
  elsif ($EST_F{$g0} || $EST_F{plain($first)})
    { ($gender, $why) = ('F', 'Estonian name') }
  elsif ($EST_M{$g0} || $EST_M{plain($first)})
    { ($gender, $why) = ('M', 'Estonian name') }
  elsif ($sur =~ /(?:ova|eva|ina|aja)$/)
    { ($gender, $why) = ('F', 'Russian surname') }
  elsif ($sur =~ /(?:ov|ev)$/)
    { ($gender, $why) = ('M', 'Russian surname') }
  ($gender, $why) = ($MANUAL{$rank}, 'by hand') if $MANUAL{$rank};
  push @flag, "GENDER $rank | $first $last | $gender ($why)"
    if $gender eq '?' || $why eq 'Russian surname';
  $n{$gender}++;
  # The points of the deceased are all-time, not 2025's: they go in
  # MP_dead, and MPcurrent 2025 is 0.
  my $mpdead = '';
  ($mp, $mpdead) = ('0.0', $mp) if $dy ne '';
  print $fo join('|', $rank, $last, $first, $gender, $cat, $mp, $by, $dy,
    $mpdead), "\n";
}
open my $fy, '>', $years or die;
print $fy $_->[1] for sort { $a->[0] <=> $b->[0] } @wbfyears;
open my $ff, '>', $flags or die;
print $ff "$_\n" for sort @flag;
print scalar(@rows), " players, ", scalar(@wbfyears), " in wbf.txt\n";
print "$_ $n{$_}\n" for sort keys %n;
