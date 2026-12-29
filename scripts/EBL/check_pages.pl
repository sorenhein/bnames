#!/usr/bin/perl
# Compare the WBF player pages with wbf.txt: names, countries, genders,
# and collect birth and death years.
#
# Usage: perl check_pages.pl wbf.txt pagedir outdir

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));
use Encode qw(decode);
use HTML::TreeBuilder;
use Unicode::Normalize qw(NFD);

my ($wbf_file, $pagedir, $outdir) = @ARGV;

# wbf.txt blocks, by WBF and WBF_DEPRECATED number.
my (%block, %holder);
{
  open my $fh, '<:encoding(UTF-8)', $wbf_file or die "$wbf_file: $!";
  local $/ = '';
  while (my $b = <$fh>)
  {
    my %p = (cdep => [], wdep => []);
    for my $line (split /\n/, $b)
    {
      my ($tag, $val) = $line =~ /^(\S+)\s?(.*)$/ or next;
      if ($tag eq 'NAME') { $p{name} = $val }
      elsif ($tag eq 'COUNTRY') { $p{country} = $val }
      elsif ($tag eq 'COUNTRY_DEPRECATED') { push @{$p{cdep}}, $val }
      elsif ($tag eq 'WBF') { $p{wbf} = $val }
      elsif ($tag eq 'WBF_DEPRECATED') { push @{$p{wdep}}, $val }
      elsif ($tag eq 'GENDER') { $p{gender} = $val }
      elsif ($tag eq 'BIRTH_EXACT') { $p{birth} = $val }
      elsif ($tag eq 'DEATH_EXACT') { $p{death} = $val }
    }
    next unless defined $p{wbf};
    $block{$p{wbf}} = \%p;
    $holder{$_} = $p{wbf} for @{$p{wdep}};
  }
}

my %SECTIONS = map { $_ => 1 } (
  'Playing Record (Team Events)',
  'Playing Record (Pairs or Individual Events)');
my $ROLE = qr/^(npc|ncp|co-npc|asst\.? npc|ass\. npc|vpc|pc|coach|coah|
  captain|manager)\s+of\b/ix;

sub clean
{
  my ($s) = @_;
  $s =~ s/\x{a0}/ /g;
  $s =~ s/\s+/ /g;
  $s =~ s/^ | $//g;
  return $s;
}

my %FOLD = ('ß' => 'ss', 'ø' => 'o', 'Ø' => 'o', 'æ' => 'ae',
  'Æ' => 'ae', 'ł' => 'l', 'Ł' => 'l', 'đ' => 'd', 'Đ' => 'd',
  'ð' => 'd', 'þ' => 'th', 'ı' => 'i', 'œ' => 'oe');

sub fold
{
  my ($s) = @_;
  $s =~ s/([ßøØæÆłŁđĐðþıœ])/$FOLD{$1}/g;
  $s = NFD($s);
  $s =~ s/\p{Mn}//g;
  return lc $s;
}

sub tokens
{
  my ($s) = @_;
  $s =~ s/\([^)]*\)//g;
  $s = fold($s);
  return grep { length } split /[^a-z]+/, $s;
}

sub dist
{
  my ($a, $b) = @_;
  my @d = (0 .. length $b);
  for my $i (1 .. length $a)
  {
    my @n = ($i);
    for my $j (1 .. length $b)
    {
      my $c = (substr($a, $i - 1, 1) eq substr($b, $j - 1, 1)) ? 0 : 1;
      my $m = $d[$j - 1] + $c;
      $m = $d[$j] + 1 if $d[$j] + 1 < $m;
      $m = $n[$j - 1] + 1 if $n[$j - 1] + 1 < $m;
      push @n, $m;
    }
    @d = @n;
  }
  return $d[-1];
}

sub token_fits
{
  my ($x, $y) = @_;
  return 1 if $x eq $y;
  return 1 if length $x >= 3 && length $y >= 3 &&
    (index($x, $y) == 0 || index($y, $x) == 0);
  my $l = length $x < length $y ? length $x : length $y;
  return 0 if $l < 4;
  return dist($x, $y) <= ($l >= 7 ? 2 : 1);
}

# 'none': no token in common; 'surname': the surnames share nothing.
sub name_fit
{
  my ($page, $wbf) = @_;
  my @p = tokens($page);
  my @w = tokens($wbf);
  my $any = 0;
  for my $x (@p) { for my $y (@w) { $any = 1 if token_fits($x, $y) } }
  return 'none' unless $any;

  # Surnames: the upper-case words at the end.
  my ($ps) = $page =~ /((?:\b[[:upper:]'’-]{2,}\b\s*)+)$/;
  my ($ws) = $wbf =~ /((?:\b[[:upper:]'’-]{2,}\b\s*)+)$/;
  return 'ok' unless defined $ps && defined $ws;
  my @ps = tokens($ps);
  my @ws = tokens($ws);
  my $sur = 0;
  for my $x (@ps) { for my $y (@ws) { $sur = 1 if token_fits($x, $y) } }
  return $sur ? 'ok' : 'surname';
}

sub ckey
{
  my ($c) = @_;
  $c = fold($c);
  $c =~ s/[^a-z]//g;
  return $c;
}

opendir my $dh, $pagedir or die "$pagedir: $!";
my @pages = sort { $a <=> $b } map { /^(\d+)\.html$/ ? $1 : () }
  readdir $dh;
closedir $dh;

my (@bad_none, @bad_sur, @bad_country, @country_old, @bad_gender,
  @women_m, @years, @nopage_block, %seen_block);
my ($n_pages, $n_cat) = (0, 0);

for my $pno (@pages)
{
  open my $fh, '<:raw', "$pagedir/$pno.html" or die;
  my $raw = do { local $/; <$fh> };
  close $fh;
  my $tree = HTML::TreeBuilder->new_from_content(
    decode('iso-8859-1', $raw));
  my $form = $tree->look_down('_tag', 'form', 'name', 'controlfrm');
  my $h3 = $form && $form->look_down('_tag', 'h3');
  if (! $h3)
  {
    $tree->delete;
    next;
  }
  $n_pages++;
  my $pname = clean($h3->as_text);
  my $span = $form->look_down('_tag', 'span', 'class', 'country');
  my $pcountry = $span ? clean($span->as_text) : '';

  # Category (Open / Women), when shown.
  my $pcat = '';
  for my $lab ($form->look_down('_tag', 'label'))
  {
    next unless clean($lab->as_text) eq 'Category';
    my $div = $lab->parent;
    my $next = $div->right;
    $pcat = clean($next->as_text) if ref $next;
  }

  # Years under the WBF code.
  my ($birth, $death, $deceased) = ('', '', 0);
  for my $st ($form->look_down('_tag', 'strong'))
  {
    my $t = clean($st->as_text);
    if ($t =~ /\((\d{4}|\?\?)-(\d{4})\)/)
    {
      ($birth, $death) = ($1 eq '??' ? '' : $1, $2);
    }
    $deceased = 1 if $t =~ /\(Deceased\)/;
  }

  # Women's events in the playing records, not as npc or coach.
  my @women;
  my @titles = $form->look_down('_tag', 'table', 'class',
    qr/table-titlerow/);
  my @tables = $form->look_down('_tag', 'table', 'class',
    qr/table-edit/);
  for my $i (0 .. $#titles)
  {
    next unless $SECTIONS{clean($titles[$i]->as_text)};
    my $table = $tables[$i] or next;
    for my $tr ($table->look_down('_tag', 'tr'))
    {
      my @td = $tr->look_down('_tag', 'td');
      next unless @td >= 4;
      my $event = clean($td[1]->as_text);
      my $team = clean($td[3]->as_text);
      next if $team =~ $ROLE;
      if ($event =~ /\b(Women|Ladies)/i || $team =~ /\bWomen team$/i)
      {
        my $y = clean($td[0]->as_text);
        push @women, "$y $event";
      }
    }
  }
  $tree->delete;

  my $wno = exists $block{$pno} ? $pno : $holder{$pno};
  if (! defined $wno)
  {
    push @nopage_block, $pno;
    next;
  }
  my $b = $block{$wno};
  my $dep = ($wno ne $pno);
  my $tag = $dep ? "WBF_DEPRECATED $pno in WBF $wno" : "WBF $pno";
  $seen_block{$wno} = 1;

  my $fit = name_fit($pname, $b->{name});
  push @bad_none, "$tag | page: $pname | wbf.txt: $b->{name}"
    if $fit eq 'none';
  push @bad_sur, "$tag | page: $pname | wbf.txt: $b->{name}"
    if $fit eq 'surname';

  if (! $dep && $pcountry ne '' &&
    ckey($pcountry) ne ckey($b->{country}))
  {
    my $old = grep { ckey($_) eq ckey($pcountry) } @{$b->{cdep}};
    my $line = "$tag | $b->{name} | page: $pcountry | wbf.txt: " .
      "$b->{country}";
    if ($old) { push @country_old, $line }
    else { push @bad_country, $line }
  }

  if ($pcat ne '')
  {
    $n_cat++;
    my $g = $pcat eq 'Open' ? 'M' : ($pcat eq 'Women' ? 'F' : '');
    push @bad_gender, "$tag | $b->{name} | page: $pcat | wbf.txt: " .
      "GENDER $b->{gender}"
      if $g ne '' && $g ne $b->{gender};
  }
  if (@women && $b->{gender} ne 'F')
  {
    push @women_m, "$tag | $b->{name} | GENDER $b->{gender} | " .
      scalar(@women) . " women's events, e.g. $women[0]";
  }

  if ($birth ne '' || $death ne '' || $deceased)
  {
    my @have;
    push @have, "BIRTH_EXACT $b->{birth}" if defined $b->{birth};
    push @have, "DEATH_EXACT $b->{death}" if defined $b->{death};
    push @years, join("\t", $wno, $pno, $b->{name},
      $birth, $death, ($deceased ? 'deceased' : ''), join(', ', @have));
  }
}

sub write_list
{
  my ($file, $head, @lines) = @_;
  open my $fo, '>', "$outdir/$file" or die;
  print $fo "# $head (", scalar(@lines), ")\n";
  print $fo "$_\n" for @lines;
  close $fo;
  printf "%-22s %5d  %s\n", $file, scalar(@lines), $head;
}

print "$n_pages pages with a name, $n_cat with a category\n";
write_list('names_none.txt', 'No name token in common', @bad_none);
write_list('names_surname.txt', 'Surnames share nothing', @bad_sur);
write_list('country_bad.txt', 'Country differs', @bad_country);
write_list('country_old.txt',
  'Country differs, page country is a COUNTRY_DEPRECATED', @country_old);
write_list('gender_cat.txt', 'Category contradicts GENDER', @bad_gender);
write_list('gender_women.txt', "Not F, but played women's events",
  @women_m);
write_list('years.tsv',
  'WBF, page, name, birth, death, deceased, already in wbf.txt', @years);
write_list('page_no_block.txt', 'Page with no block in wbf.txt',
  @nopage_block);
my @block_no_page = grep { ! $seen_block{$_} } sort { $a <=> $b }
  keys %block;
write_list('block_no_page.txt', 'Block with no page', @block_no_page);
