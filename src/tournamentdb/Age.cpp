/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "Age.h"
#include "../util/utils.h"


bool Age::set(const string_view s)
{
  if (s == "Open")
    kind = Kind::OPEN;
  else if (s == "Seniors")
    kind = Kind::SENIORS;
  else if (s == "Juniors")
    kind = Kind::JUNIORS;
  else if (s == "Schools")
    kind = Kind::SCHOOLS;
  else if (s == "Kids")
    kind = Kind::KIDS;
  else
  {
    unsigned n;
    if (s.size() < 2 || (s[0] != 'O' && s[0] != 'U') ||
        ! parseUnsignedInRange(s.substr(1), 1, 99, n))
      return false;

    kind = (s[0] == 'O' ? Kind::OVER : Kind::UNDER);
    limit = n;
    return true;
  }

  limit = 0;
  return true;
}


bool Age::empty() const
{
  return kind == Kind::NONE;
}


string Age::str() const
{
  switch (kind)
  {
    case Kind::OPEN: return "Open";
    case Kind::SENIORS: return "Seniors";
    case Kind::OVER: return "O" + to_string(limit);
    case Kind::JUNIORS: return "Juniors";
    case Kind::UNDER: return "U" + to_string(limit);
    case Kind::SCHOOLS: return "Schools";
    case Kind::KIDS: return "Kids";
    default: return "";
  }
}
