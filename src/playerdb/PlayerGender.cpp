/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "PlayerGender.h"


bool PlayerGender::set(const string_view s)
{
  if (s == "M")
    kind = Kind::MALE;
  else if (s == "F")
    kind = Kind::FEMALE;
  else if (s == "?")
    kind = Kind::UNKNOWN;
  else
    return false;

  return true;
}


bool PlayerGender::empty() const
{
  return kind == Kind::NONE;
}


bool PlayerGender::isMale() const
{
  return kind == Kind::MALE;
}


bool PlayerGender::isFemale() const
{
  return kind == Kind::FEMALE;
}


string PlayerGender::str() const
{
  switch (kind)
  {
    case Kind::MALE: return "M";
    case Kind::FEMALE: return "F";
    case Kind::UNKNOWN: return "?";
    default: return "";
  }
}
