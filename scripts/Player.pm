#!perl

package Player;

use strict;
use warnings;
use Exporter;
use v5.10;

use lib '.';


my %FIELDS_KEEP =
(
  NAME => 1,
  NAME_DEPRECATED => 1,
  NAME_PREFERRED => 1,
  COUNTRY => 1,
  COUNTRY_DEPRECATED => 1,
  EBL => 1,
  GENDER => 1,
  BIRTH_EXACT => 1,
  DEATH_EXACT => 1,
);


my %FIELDS_DISCARD =
(
  WBF => 1,
  WBF_DEPRECATED => 1,
  TOURNAMENT => 1
);


sub new
{
  my $class = shift;
  return bless {}, $class;
}


sub set
{
  my ($self, $hash) = @_;

  for my $field (sort keys %$hash)
  {
    if (exists $FIELDS_KEEP{$field})
    {
      if ($field eq 'NAME_PREFERRED')
      {
        # OK to overwrite.
        $self->{FIELDS}{NAME} = $hash->{$field};
      }
      elsif (exists $self->{FIELDS}{$field} &&
          $self->{FIELDS}{$field} ne $hash->{$field})
      {
        print_hash($hash);
        die "Overwrite field $field, was $self->{FIELDS}{$field}";
      }
      else
      {
        $self->{FIELDS}{$field} = $hash->{$field};
      }
    }
    elsif (! exists $FIELDS_DISCARD{$field})
    {
      print_hash($hash);
      die "Unexpected field $field";
    }
  }

  if (! exists $self->{FIELDS}{NAME})
  {
    print_hash($hash);
    die "No NAME field";
  }

  $self->analyze_name();
}


# The EBL file writes names as
#
#   [title] given-names SURNAME [dynast] [(n)]
#
# as in the C++ PlayerName: the surname is the run of words in capitals
# at the end (particles included, as in DE MEL, and Mc or Mac before
# capitals, as in McDONALD); the given names come before it, with
# initials as A. and "-" for an unknown given name.  The title is Dr.,
# Capt, Baron, Count or Lady, the dynast Jr., Sr., II, III or IV, and
# (n) numbers players with the same name.  Words in brackets are
# alternatives or nicknames.  The single letters A and U are given
# names, not surnames.
#
# Sets LAST and GIVEN (lists of words, split at hyphens), and TITLE,
# NAME_DYNAST, NAME_INSTANCE and NICKNAME when present.

my %TITLES = map { $_ => 1 } qw(Dr. Capt Baron Count Lady);
my %DYNASTS = map { $_ => 1 } qw(Jr. Sr. II III IV);


# 2 for a word in capitals, 1 for a short one that can only be inside a
# surname (Y, A, 'T as in SACRISTAN Y MORENO, TJON A TSOI, VAN 'T
# HOENDERDAL), 0 otherwise.  Initials (A.) are never in a surname.
sub surname_kind
{
  my ($word) = @_;

  $word =~ s/^Ma?c(?=\p{Lu})//;     # McDONALD, MacDONALD
  return 0 if $word =~ /\p{Ll}/;    # Any lower case
  return 0 if $word =~ /\.$/;
  my $letters = () = $word =~ /\p{L}/g;
  return $letters >= 2 ? 2 : ($letters == 1 ? 1 : 0);
}


sub is_surname_word
{
  my ($word) = @_;
  return surname_kind($word) == 2;
}


sub analyze_name
{
  my ($self) = @_;

  if (! exists $self->{FIELDS}{NAME})
  {
    print_hash($self->{FIELDS});
    die "No NAME field";
  }

  my $name = $self->{FIELDS}{NAME};

  # Brackets first, as they may hold several words.  (n) stays.
  while ($name =~ s/\s*\(([^()]*\D[^()]*)\)//)
  {
    push @{$self->{NICKNAME}}, $1;
  }

  my @a = split ' ', $name;

  if (@a && $a[-1] =~ /^\((\d+)\)$/)
  {
    push @{$self->{NAME_INSTANCE}}, $1;
    pop @a;
  }

  # A dynast follows a surname (Yasuaki II has none).
  if ($#a >= 2 && exists $DYNASTS{$a[-1]} && is_surname_word($a[-2]))
  {
    push @{$self->{NAME_DYNAST}}, pop @a;
  }

  if ($#a >= 2 && exists $TITLES{$a[0]})
  {
    push @{$self->{TITLE}}, shift @a;
  }

  # The surname is the run of capital words at the end, which starts
  # and ends with a full one.
  my $first_surname = scalar @a;
  my $i = $#a;
  while ($i >= 0 && (my $kind = surname_kind($a[$i])) > 0)
  {
    last if $kind == 1 && $i == $#a;
    $first_surname = $i if $kind == 2;
    $i--;
  }

  if ($first_surname == scalar @a)
  {
    warn "Malformed NAME, no surname: $self->{FIELDS}{NAME}";
    return;
  }
  if ($first_surname == 0)
  {
    warn "Malformed NAME, no given name: $self->{FIELDS}{NAME}";
    return;
  }

  # Hyphens separate words, as in the names of the results.
  for my $i (0 .. $#a)
  {
    my $field = ($i < $first_surname ? 'GIVEN' : 'LAST');
    my @parts = ($a[$i] eq '-' ? ('-') :
      grep { $_ ne '' } split /-/, $a[$i]);
    push @{$self->{$field}}, @parts;
  }
}


sub formatted_name
{
  my ($self) = @_;

  my $s = '';
  for my $field (qw(LAST GIVEN))
  {
    if (exists $self->{$field})
    {
      if ($s ne '') 
      {
        $s .= ' ';
      }
      $s .= join ' ', @{$self->{$field}};
    }
  }
  return $s;
}


sub print_hash
{
  # Not a member method.
  my ($hash) = @_;

  for my $field (keys %$hash)
  {
    print "$field $hash->{$field}\n";
  }
}

1;
