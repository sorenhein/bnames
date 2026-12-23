#!perl

package Read_EBL;

use strict;
use warnings;
use Exporter;
use v5.10;

use open ':std', ':encoding(UTF-8)';

our @ISA = qw(Exporter);
our @EXPORT_OK = qw(read_EBL);

my @MANDATORY = qw(EBL NAME COUNTRY GENDER);


sub player_has_basics
{
  my ($hash, $lno) = @_;

  for my $field (@MANDATORY)
  {
    if (! exists $hash->{$field})
    {
      print "$lno: Missing field $field";
      return 0;
    }
  }
  return 1;
}


sub read_EBL
{
  my ($fname, $ebl_hash, $name_hash) = @_;

  open my $fh, '<:encoding(UTF-8)', $fname or die "Cannot read $fname: $!";

  my $lno = 0;
  my $bound = 0;
  my $player;
  my %chunk = ();
  my @deprecated = ();   # EBL_DEPRECATED numbers of the chunk

  while (my $line = <$fh>)
  {
    chomp $line;
    $lno++;
    
    if ($bound == 0) # Looking for NAME
    {
      if ($line =~ /^NAME (.+)$/)
      {
        $chunk{NAME} = $1;
        $bound = 1;
      }
      elsif ($line ne '')
      {
        die "$lno, expected NAME: $line";
      }
    }
    elsif ($bound == 1) # Looking for more player information
    {
      if ($line eq '')
      {
        if (! player_has_basics(\%chunk, $lno))
        {
          die "$lno: Bad player";
        }

        $player = Player->new();
        $player->set(\%chunk);
        my $formatted_name = $player->formatted_name();
        push @{$name_hash->{$formatted_name}}, $player;
        $ebl_hash->{$chunk{EBL}} = $player;

        # Old numbers lead to the same player.  We don't set the
        # name hash.
        for my $old (@deprecated)
        {
          die "$lno: EBL_DEPRECATED $old is also a player"
            if exists $ebl_hash->{$old};
          $ebl_hash->{$old} = $player;
        }

        %chunk = ();
        @deprecated = ();
        $bound = 0;
      }
      elsif ($line =~ /^EBL_DEPRECATED (\d+)$/)
      {
        push @deprecated, $1;
      }
      elsif ($line =~ /^([A-Z_]+) (.+)$/)
      {
        $chunk{$1} = $2;
      }
      else
      {
        die "$lno: $line";
      }
    }
  }

  close $fh;
}

1;
