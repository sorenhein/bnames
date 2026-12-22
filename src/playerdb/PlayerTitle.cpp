/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <vector>

#include "PlayerTitle.h"


namespace
{
  struct TitleInfo
  {
    string_view text;

    // The countries that use it, or empty for all.
    vector<string_view> countries;
  };

  // By Kind, after NONE.
  const TitleInfo TITLES[] =
  {
    {"Dr.", {}},
    {"Capt", {}},
    {"Baron", {"CAN", "DEU", "FRA"}},
    {"Count", {"SWE"}},
    {"Lady", {"GBR"}}
  };

  const size_t NUM_TITLES = sizeof(TITLES) / sizeof(TITLES[0]);
}


bool PlayerTitle::set(const string_view s)
{
  for (size_t i = 0; i < NUM_TITLES; i++)
  {
    if (TITLES[i].text == s)
    {
      kind = static_cast<Kind>(i + 1);
      return true;
    }
  }
  return false;
}


bool PlayerTitle::empty() const
{
  return kind == Kind::NONE;
}


bool PlayerTitle::validFor(const string& country) const
{
  if (kind == Kind::NONE)
    return true;

  const auto& list = TITLES[static_cast<size_t>(kind) - 1].countries;
  return list.empty() ||
    find(list.begin(), list.end(), country) != list.end();
}


string PlayerTitle::str() const
{
  return kind == Kind::NONE ? "" :
    string(TITLES[static_cast<size_t>(kind) - 1].text);
}
