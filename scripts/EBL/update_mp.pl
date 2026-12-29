# Rewrite the WBF_OPEN/WOMEN/MIXED/SENIOR lines of wbf.txt from the
# ranking grids on the player pages.  Usage: update_mp.pl wbf.txt dir out
use strict; use warnings;
my ($wbf, $dir, $outf) = @ARGV;
our $DIR = $dir;
sub page {
  my $w = shift;
  open my $h, '<', "$DIR/$w.html" or return;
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

my %drop = (27112 => {WOMEN => 1}, 11728 => {OPEN => 1});
my %use_larger_dep = (8588 => 1);

sub has { my $q = shift; $q && ($q->{mp} ne '' || $q->{rank} ne '') }
sub num_eq { my ($a, $b) = @_; $a ne '' && $b ne '' && abs($a - $b) < 0.001 }

# Read blocks as line arrays.
open my $f, '<', $wbf or die; my @lines = <$f>; close $f;
my (@blocks, @cur);
for (@lines) { push @cur, $_; if (/^\s*$/) { push @blocks, [@cur]; @cur = () } }
push @blocks, [@cur] if @cur;

my (%n, @flags);
open my $o, '>', $outf or die;
for my $b (@blocks) {
  my ($w) = map { /^WBF (\d+)/ ? $1 : () } @$b;
  my @dep = map { /^WBF_DEPRECATED (\d+)/ ? $1 : () } @$b;
  my ($name) = map { /^NAME (.*)/ ? $1 : () } @$b;
  if (! defined $w || ! grep { /^WBF_(OPEN|WOMEN|MIXED|SENIOR) / } @$b) {
    print $o @$b; next;
  }
  my $p = page($w) // {};
  my %src;
  for my $c (keys %$p) { if (has($p->{$c})) { $src{$c} = $w } else { delete $p->{$c} } }
  for my $d (@dep) {
    my $dp = page($d) or next;
    for my $c (keys %$dp) {
      next unless has($dp->{$c});
      if (! $p->{$c} || ($use_larger_dep{$w} && $dp->{$c}{mp} > $p->{$c}{mp})) {
        $p->{$c} = $dp->{$c}; $src{$c} = $d;
      }
    }
  }
  my @out;
  for my $l (@$b) {
    my ($c, $v) = $l =~ /^WBF_(OPEN|WOMEN|MIXED|SENIOR) (.*?)\s*$/ or do { push @out, $l; next };
    if ($drop{$w}{$c}) { $n{dropped}++; push @flags, "WBF $w | $name | dropped WBF_$c $v (not on page)"; next }
    my $q = $p->{$c};
    if (! $q) { $n{kept}++; push @out, $l; next }
    my ($d, $r, $t, $mp, $pp) = split /\|/, $v, -1;
    $_ //= '' for $mp, $pp;
    my $nmp = (num_eq($mp, $q->{mp}) || ($mp ne q{} && $q->{mp} =~ /^\d+$/ && abs($mp - $q->{mp}) <= 0.5)) ? $mp : $q->{mp};
    my $npp = num_eq($pp, $q->{pp}) ? $pp : $q->{pp};
    my $new = "WBF_$c 2026-12|$q->{rank}|$q->{title}|$nmp|$npp\n";
    $n{updated}++;
    $n{changed}++ if "$r|$t|$mp|$pp" ne "$q->{rank}|$q->{title}|$nmp|$npp";
    push @flags, "WBF $w | $name | WBF_$c from deprecated page $src{$c}: $v -> " . ($new =~ s/^\S+ //r =~ s/\n//r)
      if $src{$c} != $w;
    push @out, $new;
  }
  my %have = map { /^WBF_(OPEN|WOMEN|MIXED|SENIOR) / ? ($1 => 1) : () } @out;
  for my $c (sort keys %$p) {
    next if $have{$c} || $drop{$w}{$c};
    push @flags, "WBF $w | $name | NEW category $c on page, not added";
  }
  print $o @out;
}
close $o;
print "$_ $n{$_}\n" for sort keys %n;
print "$_\n" for @flags;
