# Compare WBF_OPEN/WOMEN/MIXED/SENIOR in wbf.txt with the ranking grid
# on each player page.  Usage: check_mp.pl wbf.txt players_dir outdir
use strict; use warnings;
my ($wbf, $dir, $out) = @ARGV;
mkdir $out;
my (%blk, $cur, $nm);
open my $f, '<', $wbf or die;
while (<$f>) {
  chomp; s/\r//;
  if (/^NAME (.*)/) { $nm = $1; next }
  if (/^WBF (\d+)/) { $cur = $1; $blk{$cur} = { name => $nm }; next }
  if (/^$/) { undef $cur; undef $nm; next }
  next unless defined $cur;
  if (/^WBF_DEPRECATED (\d+)/) { push @{$blk{$cur}{dep}}, $1 }
  if (/^WBF_(OPEN|WOMEN|MIXED|SENIOR) (.*)/) {
    my ($d, $r, $t, $mp, $pp) = split /\|/, $2;
    $blk{$cur}{rank}{$1} = { date => $d, rank => $r, title => $t,
      mp => $mp, pp => $pp };
  }
}
sub page {
  my $w = shift;
  open my $h, '<', "$dir/$w.html" or return;
  local $/; my $c = <$h>;
  return unless $c =~ /people-finder-top/;
  my ($grid) = $c =~ /<label>Category<\/label>(.*?)(?:<!--col-md-3-->|table-titlerow|In each category)/s or return {};
  my @rows = split /<div class="row">/, $grid;
  my @cats = map { uc =~ s|SENIORS|SENIOR|r } (shift(@rows) =~ />\s*(\w+)\s*<\/a>/g);
  my %p;
  for my $r (@rows) {
    my ($lab) = $r =~ /<label>(.*?)<\/label>/ or next;
    my @v = $r =~ /<div class="col-md-\d+ col-xs-\d+">(.*?)<\/div>/gs;
    shift @v;
    for my $i (0..$#cats) {
      my $x = $v[$i] // q{}; $x =~ s/<[^>]+>//g; $x =~ s/\s+//g;
      $p{$cats[$i]}{lc $lab} = $x;
    }
  }
  $p{$_} //= {} for @cats;
  return \%p;
}
my (@rankd, @ppd, @extra, %n, @gone, @mpdown, @mpup, @title, @nogrid);
my %order = (''=>0);
my @titles = qw(WSM WM WGM WIM WLM WMM WEM WRM WGLM);
for my $w (sort { $a <=> $b } keys %blk) {
  my $b = $blk{$w};
  next unless $b->{rank};
  my $p = page($w);
  if (! defined $p) { $n{nopage}++; next }
  for my $dw (@{$b->{dep} // []}) {
    my $dp = page($dw) or next;
    for my $c (keys %$dp) { $p->{$c} //= $dp->{$c}; $n{fromdep}++ if $p->{$c} == $dp->{$c} && $b->{rank}{$c}; }
  }
  $n{blocks}++;
  my $head = "WBF $w | " . ($b->{name} // '?');
  for my $c (sort keys %$p) { push @extra, "$head | page has $c: MP $p->{$c}{mp} rank $p->{$c}{rank} $p->{$c}{title}" unless $b->{rank}{$c} }
  for my $cat (sort keys %{$b->{rank}}) {
    my $o = $b->{rank}{$cat};
    $n{lines}++;
    my $q = $p->{$cat};
    if (! $q) { push @gone, "$head | WBF_$cat $o->{date}|$o->{rank}|$o->{title}|$o->{mp}|$o->{pp} | page has: " . (join(',', sort keys %$p) || 'no grid'); next }
    my ($om, $pm) = ($o->{mp}, $q->{mp});
    $pm =~ s/[^\d.]//g; $pm = 0 if $pm eq '';
    my $d = $pm - $om;
    my $line = "$head | $cat | wbf $o->{date} MP $om rank $o->{rank} $o->{title} | page MP $pm rank $q->{rank} $q->{title}";
    if ($d < -1) { push @mpdown, sprintf("%9.2f  %s", $d, $line) }
    elsif ($d > 100 && $d > $om) { push @mpup, sprintf("%9.2f  %s", $d, $line) }
    else { $n{mpok}++ }
    $n{rank_same}++ if ($q->{rank} // "") eq ($o->{rank} // "");
    push @rankd, "$line | rank $o->{rank} vs $q->{rank}" if ($q->{rank} // "") ne ($o->{rank} // "");
    $n{pp_same}++ if ($q->{pp} ne "" && $o->{pp} ne "" && abs($q->{pp} - $o->{pp}) < 0.01);
    push @ppd, "$line | PP $o->{pp} vs $q->{pp}" unless ($q->{pp} ne "" && $o->{pp} ne "" && abs($q->{pp} - $o->{pp}) < 0.01);
    my ($ot, $pt) = ($o->{title} // '', $q->{title} // '');
    s/\s+//g for $ot, $pt;
    push @title, "$line" if $ot ne $pt;
  }
}
sub wr { my ($fn, $h, @l) = @_; open my $o, '>', "$out/$fn" or die;
  print $o "# $h (", scalar @l, ")\n", map { "$_\n" } @l; close $o;
  printf "%-14s %6d  %s\n", $fn, scalar @l, $h }
print "$n{blocks} blocks with pages, $n{lines} ranking lines, $n{mpok} MP fine; ", $n{nopage}//0, " blocks without a page\n";
wr('mp_gone.txt', 'Category in wbf.txt, not on page', @gone);
wr('mp_down.txt', 'Page MP below wbf.txt MP', sort { (split " ", $a)[0] <=> (split " ", $b)[0] } @mpdown);
wr('mp_up.txt', 'Page MP more than doubled and +100', sort { (split " ", $b)[0] <=> (split " ", $a)[0] } @mpup);
print "from deprecated pages $n{fromdep}; rank same $n{rank_same}, PP same $n{pp_same}\n";
wr("mp_rank.txt", "Rank differs", @rankd);
wr("mp_pp.txt", "PP differs", @ppd);
wr("mp_extra.txt", "Category on page, not in wbf.txt", @extra);
wr('mp_title.txt', 'Title differs', @title);
