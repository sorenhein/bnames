#!perl

# Downloads the WBF player pages, one HTML file per player, to
# ~/data/EBL/players/<number>.html, from the old repository on
# db.worldbridge.org.  (The person pages of www.worldbridge.org are
# behind a Cloudflare challenge that turns scripts away.)
#
#   perl get_html.pl [N]
#
# It can be run from any directory.  The numbers come from list.txt
# next to this script, one per line (the WBF numbers of wbf.txt), and
# are taken in that order.  A number is skipped if its file is already
# there, or if it is in ~/data/EBL/players/failed.txt (a download that
# failed before; take it out of that file to try again).  So the
# script starts from the first number it hasn't got yet.  With N it
# stops after N new files, otherwise it goes on to the end of the list.
#
# Each page is written to a temporary file first and renamed when it is
# complete, so an interrupted run does not leave a partial page that
# would count as done.
#
# $ERRORS sets how a failed download is reported: 'short' gives the
# status, 'full' also the response headers, and saves the response
# body (often the server's error page) to
# ~/data/EBL/players/<number>.err.

use strict;
use warnings;
use v5.10;

use FindBin;
use IO::Handle;
use WWW::Mechanize;
use HTTP::Cookies;

die "Usage: perl get_html.pl [N]\n"
  unless $#ARGV == -1 || ($#ARGV == 0 && $ARGV[0] =~ /^[1-9]\d*$/);
my $max_new = ($#ARGV == 0 ? $ARGV[0] : 0); # 0: no limit

# The list sits next to this script, the files go to ~/data/EBL.
my $list_file = "$FindBin::Bin/list.txt";
my $outdir = "$ENV{HOME}/data/EBL/players";
my $failed_file = "$outdir/failed.txt";

my $sprefix = "http://db.worldbridge.org/Repository/peopleforscrappcm/person.asp";

# Seconds between requests.
my $PAUSE = 5;

# How a failed download is reported: 'short' or 'full'.
my $ERRORS = 'short';
die "\$ERRORS must be 'short' or 'full'\n"
  unless $ERRORS eq 'short' || $ERRORS eq 'full';

STDOUT->autoflush(1);

mkdir $outdir unless -d $outdir;
die "Cannot make $outdir: $!" unless -d $outdir;


# The numbers to get.

my @numbers;
read_list($list_file, \@numbers);

my %failed;
read_failed($failed_file, \%failed);

my @todo = grep { ! -e page_file($_) && ! $failed{$_} } @numbers;
my $have = grep { -e page_file($_) } @numbers;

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
$mech->add_header('Accept' => 'text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8');
$mech->add_header('Referer' => $sprefix . '?qryid=3899');

$mech->get('http://www.worldbridge.org');
warn "Could not open www.worldbridge.org: " . $mech->status . "\n"
  unless $mech->success;

my %form_data = (
  qsortadmin => '1',
  qshowcontrol => '---11------' );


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

  $form_data{qryid} = $pno;
  $mech->post($sprefix, \%form_data);
  if (! $mech->success)
  {
    report_failure($pno, $mech->response);
    print $ff "$pno\n";
    next;
  }

  my $file = page_file($pno);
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


sub report_failure
{
  my ($pno, $r) = @_;

  say "failed (", $r->status_line, ")";
  return unless $ERRORS eq 'full';

  # Client-Warning "Internal response" means that the error came from
  # LWP itself (a timeout, say), not from the server.
  say "  Client-Warning: ", $r->header('Client-Warning') // '-';
  say "  X-Died: ", $r->header('X-Died') // '-';
  say "  ", $r->headers->as_string =~ s/\n/\n  /gr;

  my $err = "$outdir/$pno.err";
  open my $fe, '>:raw', $err or die "Cannot write $err: $!";
  print $fe $r->content;
  close $fe;
  say "  Response body in $err";
}


sub page_file
{
  my ($pno) = @_;
  return "$outdir/$pno.html";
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
