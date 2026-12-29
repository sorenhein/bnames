# For flagged lines (support \t text), add page evidence: women's events
# played (not as npc/coach) and a Women ranking category.
# Usage: guess_gender.pl ... flag | pageev.pl players_dir
use strict; use warnings;
my $dir = shift;
while (my $l = <>) {
  chomp $l;
  if ($l =~ /^SET\t/) { print "$l\n"; next }
  my ($s, $t) = split /\t/, $l, 2;
  my ($w) = $t =~ /^(\d+)/;
  my ($we, $wc, $ev) = (0, 0, 0);
  if (open my $h, '<', "$dir/$w.html") {
    local $/; my $c = <$h>;
    while ($c =~ /qtournid=\d+[^>]*>([^<]*)<br>([^<]*)<\/a><\/td>(.*?)<\/tr>/gs) {
      my ($e, $rest) = ("$1 $2", $3);
      next if $rest =~ /\b(?:npc|pc|coach|captain) of/i;
      $ev++;
      $we++ if $e =~ /\b(?:Women|Ladies)/i || $rest =~ /Women team/;
    }
    $wc = 1 if $c =~ /WBFWomenRank/;
  }
  print "$s\t$t | page: $we of $ev events women's" . ($wc ? ", Women category" : "") . "\n";
}
