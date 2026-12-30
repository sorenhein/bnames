#!/usr/bin/perl
# Adds "PICTURE yes" or "PICTURE no" after the GENDER line of each
# wbf.txt block: yes if there is a picture N.jpg for its WBF number or
# one of its WBF_DEPRECATED or WBF_DELETED numbers.  An old PICTURE
# line is replaced.  The pictures in %BLANK are empty white images
# and do not count.
#
# Usage: perl wbf_pictures.pl wbf.txt jpgdir out.txt

use strict;
use warnings;
use utf8;
use open qw(:std :encoding(UTF-8));

my ($wbf_file, $jpgdir, $out_file) = @ARGV;
die "Usage: wbf_pictures.pl wbf.txt jpgdir out.txt\n" unless $out_file;

my %BLANK = map { $_ => 1 }
  qw(10523 11341 12457 16714 30666 168727 177858);

my %jpg;
opendir my $dh, $jpgdir or die "Cannot read $jpgdir\n";
for (readdir $dh)
{
  $jpg{$1} = 1 if /^(\d+)\.jpg$/ && ! $BLANK{$1};
}
closedir $dh;

open my $in, '<', $wbf_file or die "Cannot read $wbf_file\n";
open my $out, '>', $out_file or die "Cannot write $out_file\n";
my ($yes, $no, $old, $nogender) = (0, 0, 0, 0);
local $/ = '';
while (my $b = <$in>)
{
  my ($w) = $b =~ /^WBF (\d+)$/m;
  if (defined $w)
  {
    my @old = $b =~ /^WBF_(?:DEPRECATED|DELETED) (\d+)$/mg;
    my $has = $jpg{$w} || grep { $jpg{$_} } @old;
    $old++ if $has && ! $jpg{$w};
    $has ? $yes++ : $no++;
    my $line = 'PICTURE ' . ($has ? 'yes' : 'no') . "\n";
    $b =~ s/^PICTURE .*\n//mg;
    $b =~ s/^(GENDER .*\n)/$1$line/m or $nogender++;
  }
  print $out $b;
}
close $out;
print "PICTURE yes $yes ($old only by an old number), no $no; " .
  "$nogender blocks without GENDER\n";
