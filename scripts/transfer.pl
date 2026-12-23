#!perl

use strict;
use warnings;
use File::Spec;
use File::Basename;
use File::Find;
use open ':std', ':encoding(UTF-8)';

use lib '.';
use lib './Read';

use Player;

# Transfer the manually labeled names to the new 2026 structure
# in a different place.

use Read_EBL;

my $EBL_FILE = "/home/shein/data/EBL/ebl.txt";
my $TOURNAMENT_DIR = "../data/tournaments";
my $FIXING_DIR = "/cygdrive/c/Users/s.hein/Proton Drive/soren.hein/" .
  "My files/Bridge/Data/bbovg_names";

my %DIRECTIONS = (
  North => 1,
  East => 1,
  South => 1,
  West => 1
);

my @SKIP_NUMBERS =
qw(
  218 245 246 247 248
  587 588 589 590
  4453 4454 4455 4458 4459 4460 4461 4466 4467 4469
  4549 4551
  4642 4659 4662 4673
  5837 5838 5839
  6000
  6555 6556 6557 6558 6559 6560 6562 6563 6566 6567
  6569 6571 6574 6575 6576 6579 6580 6582 6583 6584
  6587 6588 6589 6592 6595 6596 6599 6601 6602 6604
  6605 6607 6608 6609 6611 6612 6613 6614 6616 6619
  6620 6621 6626 6630 6633 6635 6650 6652 6654 6658
  6662 6671 6676 6690 6697 6702 6706 6720 6723 6730
  6731 6736 6738
  6820 6821 6822 6823 6824 6826 6827 6828
  7166 7167 7168 7169 7170 7379 7380 7381 7384 7386
  7489 7590 7591 7592 7593 7594 7595 7596 7597 7598
  7599 7600 7601 7602 7603 7604 7605 7606 7607 7608
  7609 7610 7611 7612 7613 7614 7615 7616 7617 7618
  7619 7625 7626 7627 7628 7629 7630 7631 7632 7633
  7634 7635 7637 7638 7639 7640 7641 7642 7643 7644
  7645 7646 7647 7648 7649 7650 7651 7652 7653 7664
  7665 7666
  7875 7876 7877 7878 7880 7881 7882 7883 7884 7885
  8055 8056 8057 8058 8059 8060 8061 8062 8063 8064
  8066 8070 8079 8081 8082 8083 8090 8091
  8415 8416 8417 8418 8419 8420 8421 8422 8423 8424
  8425
  8479 8506
  8670 8671 8672 8673 8674 8675 8676 8677 8678 8679
  8798 8799 8800
  8920 8922 8929 8937 8943
  9002 9006
  9040 9042 9043
  50030
  54773
  75113
  81758 81771
);

my %SKIPS;
$SKIPS{$_} = 1 for @SKIP_NUMBERS;


# Get the EBL players.
my (%ebl_no_hash, %ebl_name_hash);
Read_EBL::read_EBL($EBL_FILE, \%ebl_no_hash, \%ebl_name_hash);

my %stats;

opendir(my $dh, $TOURNAMENT_DIR) or 
  die "Cannot open $TOURNAMENT_DIR: $!";

my $found_sum = 0;
my $all_sum = 0;
my %bbo_cum;
my %bbo_source;

my %orig_files_seen;

for my $tournament (
  grep {$_ ne '.' && $_ ne '..' &&
    -d "$TOURNAMENT_DIR/$_"} readdir($dh)) 
{
  my $fullt = "$TOURNAMENT_DIR/$tournament";

  opendir(my $th, $fullt)
      or do { warn "Cannot open $fullt: $!"; next; };

  for my $year (
    grep {
        -d File::Spec->catdir($fullt, $_)
        && $_ ne '.'
        && $_ ne '..'
    } readdir($th)
  ) 
  {
    my $file = File::Spec->catfile($fullt, $year, 'names.txt');
    next unless -f $file;

    my $corresp_dir = "${FIXING_DIR}/$tournament/$year";
    if (! -e $corresp_dir || ! -d $corresp_dir)
    {
      # In rare cases it straddles two years, and I've treated that
      # different in different pieces of code.
      my $year2 = $year;
      if ($year =~ /^\d\d(\d\d)$/)
      {
        $year2 .= '-' . ($1+1);
      }
      $corresp_dir = "${FIXING_DIR}/$tournament/$year2";
      if (! -e $corresp_dir || ! -d $corresp_dir)
      {
        warn "Can't find dir $tournament $year";
        next;
      }
    }
        
    my %bbo_players;
    read_manually_edited_file($file, \%bbo_players);
    next unless %bbo_players;

    opendir(my $ds, $corresp_dir) or 
      die "Cannot open $corresp_dir: $!";

    for my $stage (
      grep {$_ ne '.' && $_ ne '..' &&
        -d "$corresp_dir/$_"} readdir($ds))
    {
      my $sfile = "$corresp_dir/$stage/orig.txt";

      if (! -e $sfile)
      {
        warn "Can't find file $sfile";
      }

      $orig_files_seen{$sfile} = 1;

      edit_corr_file_with_manual($sfile, 
        $tournament, $year, $stage, \%bbo_players, \%bbo_source, 
        0, \%stats);
    }

    closedir $ds;

    my $dfile = "$corresp_dir/orig.txt";
    if (-e $dfile)
    {
      $orig_files_seen{$dfile} = 1;

      edit_corr_file_with_manual($dfile, 
        $tournament, $year, '', \%bbo_players, \%bbo_source, 0, \%stats);
    }

    # Only the unused fields -- the others have been deleted.
    for my $key (keys %bbo_players)
    {
      if (exists $bbo_cum{$key})
      {
        print "DUPLICATE $key\n";
      }
      else
      {
        @{$bbo_cum{$key}} = @{$bbo_players{$key}};
        $bbo_source{$key} = "$tournament, $year";
      }
    }
  }
  closedir $th;
}

closedir $dh;

print '-' x 98, "\n";
printf("%-50s %5s %-20s %6d %6d %6d\n",
  '', '', '',
    $stats{EQUAL} || 0, 
    $stats{EBL} || 0, 
    $stats{DIFFERENT} || 0);

print "$found_sum of $all_sum\n\n";

# Now loop over the orig files that we haven't seen.
# Probably there are manual entries in wrong places,
# so they didn't match up yet.

find(
  {
    wanted => sub 
    {
      return unless -f $_ && basename($_) eq 'orig.txt';
      return if exists $orig_files_seen{$_};

      my $orig = $_;

      my @dirs = reverse File::Spec->splitdir(dirname($orig));
      if ($#dirs < 2)
      {
        die "Confused about directories";
      }

      my ($tournament, $year, $stage);
      if ($dirs[0] =~ /^\d\d\d\d/)
      {
        $stage = '';
        $year = $dirs[0];
        $tournament = $dirs[1];
      }
      elsif ($dirs[1] =~ /^\d\d\d\d/)
      {
        $stage = $dirs[0];
        $year = $dirs[1];
        $tournament = $dirs[2];
      }
      else
      {
        die "Expected orderly dir progression";
      }

      # my $yy = substr $year, 0, 4;
      # return if $yy >= 2017;

      edit_corr_file_with_manual($orig, 
        $tournament, $year, $stage, \%bbo_cum, \%bbo_source, 1, \%stats);
    },
    no_chdir => 1,
  },
  $FIXING_DIR
);

print '-' x 98, "\n";
printf("%-50s %5s %-20s %6d %6d %6d\n",
  '', '', '',
    $stats{EQUAL} || 0, 
    $stats{EBL} || 0, 
    $stats{DIFFERENT} || 0);

print "All stats: ",
  $stats{EQUAL} + $stats{EBL} + ($stats{DIFFERENT} || 0), "\n\n";

for my $bbo (sort {$a <=> $b} keys %bbo_cum)
{
  print "Unused $bbo\n";
}

exit;

sub read_manually_edited_file
{
  my ($fname, $bbo_players) = @_;

  open(my $fh, '<', $fname)
    or do { warn "Cannot open $fname: $!"; return; };

  my $found = 0;
  my $all = 0;

  while (my $line = <$fh>) 
  {
    chomp $line;
    next unless $line =~ /\S/;

    my ($bbo, $names) = $line =~ /^(\d+)\s+(.*)$/;
    next unless defined $bbo;

    next if exists $SKIPS{$bbo};

    my @players = map {
      s/^\s+//;
      s/\s+$//;
      $_;
    } split /,/, $names;

    for my $i (0 .. $#players)
    {
      my $player = $players[$i];
      $all++;
      if (exists $ebl_name_hash{$player})
      {
        if ($#{$ebl_name_hash{$player}} != 0)
        {
          warn "$fname: $player is a multiple";
        }
        else
        {
          my $bbono = $ebl_name_hash{$player}[0]{FIELDS}{EBL};
          $players[$i] = 'EBL' . $bbono;
          $found++;
          next;
        }
      }

      # Ugly.  Should do a better player match.
      my $dedash = $player;
      $dedash =~ s/\-/ /g;

      if (exists $ebl_name_hash{$dedash})
      {
        if ($#{$ebl_name_hash{$dedash}} != 0)
        {
          warn "$fname: $dedash is a multiple";
        }
        else
        {
          my $bbono = $ebl_name_hash{$dedash}[0]{FIELDS}{EBL};
          $players[$i] = 'EBL' . $bbono;
          $found++;
        }
      }
    }

    push @{$bbo_players->{$bbo}}, @players;
  }

  # print "$fname: $found of $all\n";
  $found_sum += $found;
  $all_sum += $all;

  close $fh;
}


sub edit_corr_file_with_manual
{
  my ($file, $tournament, $year, $stage, $bbo_players,
    $bbo_source, $manual_flag, $allstats) = @_;

  # $bbo_players{$bbono} is a comma-separated string of names.
  # For each file entry:
  # - It must also exist in file (I think).  At least flag it.
  # - The number of names must be the same.
  # - If the bbo_players name is an EBL name, it replaces an
  #   original one.  But check for some similarity.
  # - If it's different, flag.
  # - If it's the same, count.
  #
  # Deletes the bbo_players fields that are used.

  open(my $fh, '<', $file)
    or do { warn "Cannot open $file: $!"; return; };

  my $gone_flag = 0;
  my $gone_str = '';
  my $gone_bbo_min = 999999;

  my %stats;
  my %out_strings;

  while (my $line = <$fh>) 
  {
    chomp $line;
    next unless $line =~ /\S/;

    if ($line !~ /^(\d+)\|(.*)\|$/)
    {
      die "$file: Malformed $line";
    }

    my ($bbo, $names) = ($1, $2);
    if (! defined $bbo_players->{$bbo})
    {
      $gone_flag = 1;
      $gone_str .= "$bbo gone, $tournament, $year, $stage\n";
      $gone_bbo_min = $bbo if $bbo < $gone_bbo_min;
      next;
    }

    my @players_orig = map {
      s/^\s+//;
      s/\s+$//;
      $_;
    } split /,/, $names;

    my $players_manual = $bbo_players->{$bbo};

    if ($#players_orig != $#$players_manual)
    {
      if ($#players_orig == 7 &&
        $#$players_manual == 3 &&
        exists $DIRECTIONS{$players_orig[4]} &&
        exists $DIRECTIONS{$players_orig[5]} &&
        exists $DIRECTIONS{$players_orig[6]} &&
        exists $DIRECTIONS{$players_orig[7]})
      {
        # OK.
      }
      else
      {
        warn "$file: Different length in $bbo ($bbo_source{$bbo})";
        next;
      }
    }

    for my $i (0 .. $#$players_manual)
    {
      my $porig = $players_orig[$i];
      my $pmanual = $players_manual->[$i];
      if ($porig eq $pmanual)
      {
        $stats{EQUAL}++;
      }
      elsif ($pmanual =~ /^EBL/ || 
        $pmanual =~ /^AUS/ ||
        $pmanual =~ /^NZL/ ||
        $pmanual =~ /^USA/ ||
        $pmanual =~ /^CAN/ ||
        $pmanual =~ /^IND/ ||
        $pmanual =~ /^CHE/ ||
        $pmanual =~ /^POL/ ||
        $pmanual =~ /^BUL/ ||
        $pmanual =~ /^PRT/ ||
        $pmanual =~ /^NIR/ ||
        $pmanual =~ /^ENG/ ||
        $pmanual =~ /^WLS/ ||
        $pmanual =~ /^DEN/ ||
        $pmanual =~ /^SWE/ ||
        $pmanual =~ /^NOR/ ||
        $pmanual =~ /^ARG/ ||
        $pmanual =~ /^PSE/)
      {
        $stats{EBL}++;
      }
      else
      {
        $stats{DIFFERENT}++;
        if ($manual_flag)
        {
          print "$bbo, $tournament, $year, $stage ($bbo_source{$bbo}): ",
            "$porig vs $pmanual\n";
        }
        else
        {
          print "$bbo, $tournament, $year, $stage: $porig vs $pmanual\n";
        }
      }
    }

    delete $bbo_players->{$bbo};

    if (exists $out_strings{$bbo})
    {
      die "Duplicate $bbo";
    }

    $out_strings{$bbo} = join ',', @$players_manual;


    # TODO The place to write a names.txt using @$players_manual
    # to the same directory as orig.txt
  }
  
  close $fh;

  if ($gone_flag && $gone_bbo_min <= 46481)
  {
    warn $gone_str;
  }

  if (1)
  {
    printf("%-50s %5s %-20s %6d %6d %6d\n",
      $tournament, $year, $stage, 
        $stats{EQUAL} || 0, 
        $stats{EBL} || 0, 
        $stats{DIFFERENT} || 0);
  }

  my $new_names;
  if ($file =~ /^(.+)orig.txt$/)
  {
    $new_names = $1 . 'names.txt';
  }
  else
  {
    die "Not an orig?";
  }

  open(my $fn, '>', $new_names)
    or do { warn "Cannot open $new_names: $!"; return; };

  my $str = '';
  for my $bb (sort {$a <=> $b} keys %out_strings)
  {
    $str .= $bb . ' ' . $out_strings{$bb} . "\n";
  }

  print $fn $str;

  close $fn;

  for my $key (keys %stats)
  {
    $allstats->{$key} += $stats{$key};
  }
}

