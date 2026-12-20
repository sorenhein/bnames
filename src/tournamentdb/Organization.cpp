/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "Organization.h"
#include "../tags/TagCodes.h"


bool Organization::set(
  const string_view s,
  const TagCodes& organizations)
{
  if (! organizations.hasCode(string(s)))
    return false;

  code = s;
  return true;
}


bool Organization::empty() const
{
  return code.empty();
}


string Organization::str() const
{
  return code;
}
