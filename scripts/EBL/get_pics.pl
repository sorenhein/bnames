#!perl

# Downloads the WBF player photos, one JPEG file per player, to
# ~/data/EBL/jpg/<number>.jpg, from
# http://db.worldbridge.org/Repository/PhotoGallery/Photos/<number>.jpg.
#
#   perl get_pics.pl [N]
#
# It can be run from any directory.  The numbers come from pictures.txt
# next to this script, one per line (the players whose page shows a
# photo named after their own number), and are taken in that order.  A
# number is skipped if its file is already there, or if it is in
# ~/data/EBL/jpg/failed.txt (a download that failed before; take it
# out of that file to try again).  So the script starts from the first
# number it hasn't got yet.  With N it stops after N new files,
# otherwise it goes on to the end of the list.
#
# A response that is not an image (such as an error page sent with
# status 200) counts as a failure, so it is not saved as a photo.
#
# Each photo is written to a temporary file first and renamed when it
# is complete, so an interrupted run does not leave a partial file that
# would count as done.

use strict;
use warnings;
use v5.10;

use FindBin;
use IO::Handle;
use WWW::Mechanize;
use HTTP::Cookies;

die "Usage: perl get_pics.pl [N]\n"
  unless $#ARGV == -1 || ($#ARGV == 0 && $ARGV[0] =~ /^[1-9]\d*$/);
my $max_new = ($#ARGV == 0 ? $ARGV[0] : 0); # 0: no limit

# The list sits next to this script, the files go to ~/data/EBL.
my $list_file = "$FindBin::Bin/pictures.txt";
my $outdir = "$ENV{HOME}/data/EBL/jpg";
my $failed_file = "$outdir/failed.txt";

my $sprefix = "http://db.worldbridge.org/Repository/PhotoGallery/Photos/";

# Seconds between requests.
my $PAUSE = 2;

STDOUT->autoflush(1);

mkdir $outdir unless -d $outdir;
die "Cannot make $outdir: $!" unless -d $outdir;


# The numbers to get.

my @numbers;
read_list($list_file, \@numbers);

my %failed;
read_failed($failed_file, \%failed);

my @todo = grep { ! -e photo_file($_) && ! $failed{$_} } @numbers;
my $have = grep { -e photo_file($_) } @numbers;

say scalar(@numbers), " numbers in $list_file, $have downloaded, ",
  scalar(keys %failed), " failed before, ", scalar(@todo), " to go";
if (! @todo)
{
  say "Nothing to do";
  exit;
}
say "Starting from $todo[0]", ($max_new ? ", at most $max_new new files" : "");


# The session.

my $mech = WWW::Mechanize->new(autocheck => 0);
$mech->cookie_jar(HTTP::Cookies->new());
$mech->agent('Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:68.0) Gecko/20100101 Firefox/68.0');
$mech->add_header('Accept-Language' => 'en-US,en;q=0.5');
$mech->add_header('Accept' => 'image/avif,image/webp,image/*,*/*;q=0.8');
$mech->add_header('Referer' =>
  'http://db.worldbridge.org/Repository/peopleforscrappcm/person.asp');


open my $ff, '>>', $failed_file or die "Cannot append to $failed_file: $!";
$ff->autoflush(1);

my $new = 0;
my $first = 1;
for my $pno (@todo)
{
  last if $max_new && $new >= $max_new;

  sleep($PAUSE) unless $first;
  $first = 0;

  print "Player $pno: ";

  $mech->get($sprefix . "$pno.jpg");
  if (! $mech->success)
  {
    say "failed (", $mech->status, ")";
    print $ff "$pno\n";
    next;
  }

  my $type = $mech->response->header('Content-Type') // '';
  if ($type !~ m{^image/}i)
  {
    say "failed (not an image: '$type')";
    print $ff "$pno\n";
    next;
  }

  my $file = photo_file($pno);
  my $tmp = "$file.part";
  open my $fh, '>:raw', $tmp or die "Cannot write $tmp: $!";
  print $fh $mech->response->content;
  close $fh or die "Cannot close $tmp: $!";
  rename $tmp, $file or die "Cannot rename $tmp to $file: $!";

  $new++;
  say length($mech->response->content), " bytes";
}

close $ff;

say "$new new files";

exit;


sub photo_file
{
  my ($pno) = @_;
  return "$outdir/$pno.jpg";
}


sub read_list
{
  my ($fname, $list_ref) = @_;

  open my $fl, '<', $fname or die "Cannot open $fname for reading: $!";
  my %seen;
  while (my $line = <$fl>)
  {
    chomp $line;
    $line =~ s/^\s+|\s+$//g;
    next if $line eq '';
    die "$fname line $.: not a number: '$line'" unless $line =~ /^\d+$/;
    push @$list_ref, $line unless $seen{$line}++;
  }
  close $fl;
}


sub read_failed
{
  my ($fname, $failed_ref) = @_;

  return unless -e $fname;
  open my $fl, '<', $fname or die "Cannot open $fname for reading: $!";
  while (my $line = <$fl>)
  {
    chomp $line;
    $failed_ref->{$line} = 1 if $line =~ /^\d+$/;
  }
  close $fl;
}
