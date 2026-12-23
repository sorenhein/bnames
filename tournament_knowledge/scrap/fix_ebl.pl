#!perl

use strict;
use warnings;
use v5.10;

# Uses edits.txt to edit names.txt.

die "perl edits.pl" unless $#ARGV == -1;

my $ebl_file = 'prelim/ebl.txt';
my $edit_file = 'edits.txt';

my @edits;
read_edits($edit_file, \@edits);

# An edit "add EBL_PREFERRED new" on an old number becomes an
# EBL_DEPRECATED old line in the block of the new number.
my %deprecated;
for my $ebl (0 .. $#edits)
{
  next unless defined $edits[$ebl] && defined $edits[$ebl]{EBL_PREFERRED};
  if ($#{$edits[$ebl]{EBL_PREFERRED}} != 0)
  {
    die "Expected exactly one redirect: $ebl";
  }
  push @{$deprecated{$edits[$ebl]{EBL_PREFERRED}[0]}}, $ebl;
}

my @TAGS = qw(
  NAME 
  NAME_PREFERRED
  NAME_DEPRECATED
  COUNTRY 
  EBL 
  EBL_DEPRECATED
  WBF 
  GENDER 
  TOURNAMENT
  DELETE);

my %TAGS_HASH;
$TAGS_HASH{$_} = 1 for @TAGS;

open my $fn, '<', $ebl_file or 
  die "Cannot open $ebl_file for reading $!";

my %buffer;
my @seen;

while (my $line = <$fn>)
{
  chomp $line;

  if ($line !~ /^\s*$/)
  {
    # Fill the buffer.
    if ( $line !~ /^(\S+)\s+(.*)$/)
    {
      die "$line: Doesn't follow format";
    }

    my ($tag, $rest) = ($1, $2);
    die "$line: Unknown tag $tag" unless defined $TAGS_HASH{$tag};

    push @{$buffer{$tag}}, $rest;
  }
  else
  {
    # Process and empty the buffer.
    next unless keys %buffer;

    if (! defined $buffer{EBL})
    {
      foreach my $tag (@TAGS)
      {
        print "$tag: $buffer{$tag}\n" if (defined $buffer{$tag})
      }
      die "Buffer does not have EBL";
    }

    if ($#{$buffer{EBL}} != 0)
    {
      die "Not exactly one EBL number";
    }

    my $ebl = $buffer{EBL}[0];
    if (defined $edits[$ebl])
    {
      if (defined $edits[$ebl]{DELETE})
      {
        # Skip
        %buffer = ();
        next;
      }

      # A number with a block can only be redirected if it is deleted.
      if (defined $edits[$ebl]{EBL_PREFERRED})
      {
        die "$ebl: Has a block and an EBL_PREFERRED edit, but no delete";
      }

      foreach my $tag (@TAGS)
      {
        next unless defined $edits[$ebl]{$tag};
        foreach my $edit (@{$edits[$ebl]{$tag}})
        {
          push @{$buffer{$tag}}, $edit;
        }
      }
    }

    if (defined $deprecated{$ebl})
    {
      push @{$buffer{EBL_DEPRECATED}}, sort { $a <=> $b }
        @{$deprecated{$ebl}};
    }

    foreach my $tag (@TAGS)
    {
      next unless defined $buffer{$tag};
      for my $entry (@{$buffer{$tag}})
      {
        print "$tag $entry\n";
      }
    }
    print "\n";

    $seen[$ebl] = 1;
    %buffer = ();
  }
}

close $fn;

# We still have some deletions to deal with, and the redirections
# must have found their blocks.

for my $ebl (sort { $a <=> $b } keys %deprecated)
{
  die "EBL_PREFERRED $ebl: No such block" unless defined $seen[$ebl];
}

for my $ebl (0 .. $#edits)
{
  next unless defined $edits[$ebl];
  next if defined $seen[$ebl];
  # A redirected number lives on as an EBL_DEPRECATED line.
  if (defined $edits[$ebl]{DELETE} && ! defined $edits[$ebl]{EBL_PREFERRED})
  {
    print "EBL $ebl\n";
    print "DELETED\n\n";
  }
}

exit;


sub read_edits
{
  my ($ename, $edits_ref) = @_;

  open my $fe, '<', $ename or die "Cannot open $ename for reading $!";
  my $line;
  my $ebl = '';
  while ($line = <$fe>)
  {
    chomp $line;
    next if $line =~ /^#/ or $line =~ /^\s*$/;

    if ($line =~ /^EBL\s+(\d+)$/)
    {
      $ebl = $1;
    }
    elsif ($line =~ /^delete$/)
    {
      push @{$edits_ref->[$ebl]{DELETE}}, 1;
    }
    else
    {
      $line =~ /^(\S+)\s+(\S+)\s+(.*)$/;
      my ($action, $tag, $rest) = ($1, $2, $3);
      if ($action eq 'add')
      {
        push @{$edits_ref->[$ebl]{$tag}}, $rest;
      }
      else
      {
        die "Unknown action: $line";
      }
    }
  }
  close $fe;
}
