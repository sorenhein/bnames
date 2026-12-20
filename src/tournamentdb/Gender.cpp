/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "Gender.h"


bool Gender::set(const string_view s)
{
  if (s == "Open")
    kind = Kind::OPEN;
  else if (s == "Men")
    kind = Kind::MEN;
  else if (s == "Women")
    kind = Kind::WOMEN;
  else if (s == "Mixed")
    kind = Kind::MIXED;
  else
    return false;

  return true;
}


bool Gender::empty() const
{
  return kind == Kind::NONE;
}


string Gender::str() const
{
  switch (kind)
  {
    case Kind::OPEN: return "Open";
    case Kind::MEN: return "Men";
    case Kind::WOMEN: return "Women";
    case Kind::MIXED: return "Mixed";
    default: return "";
  }
}
