/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "PlayerDynast.h"


namespace
{
  struct DynastInfo
  {
    string_view text;                 // As in the EBL file
    string_view key;                  // Lower case, letters only
  };

  // By Kind, after NONE.
  const DynastInfo DYNASTS[] =
  {
    {"Jr.", "jr"},
    {"Sr.", "sr"},
    {"II", "ii"},
    {"III", "iii"},
    {"IV", "iv"}
  };

  const size_t NUM_DYNASTS = sizeof(DYNASTS) / sizeof(DYNASTS[0]);
}


bool PlayerDynast::set(const string_view s)
{
  for (size_t i = 0; i < NUM_DYNASTS; i++)
  {
    if (DYNASTS[i].text == s)
    {
      kind = static_cast<Kind>(i + 1);
      return true;
    }
  }
  return false;
}


bool PlayerDynast::isKey(const string_view key)
{
  for (const auto& d: DYNASTS)
    if (d.key == key)
      return true;
  return false;
}


bool PlayerDynast::setKey(const string_view key)
{
  for (size_t i = 0; i < NUM_DYNASTS; i++)
  {
    if (DYNASTS[i].key == key)
    {
      kind = static_cast<Kind>(i + 1);
      return true;
    }
  }
  return false;
}


bool PlayerDynast::empty() const
{
  return kind == Kind::NONE;
}


string PlayerDynast::str() const
{
  return kind == Kind::NONE ? "" :
    string(DYNASTS[static_cast<size_t>(kind) - 1].text);
}
