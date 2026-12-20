/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <compare>
#include <string>
#include <string_view>

using namespace std;

class TagCodes;


// The ORGANIZATION of a tournament, such as WBF or AuBF, which must be
// a code in organizations.txt.  A default Organization is empty.

class Organization
{
  private:

    string code;                        // As written

  public:

    // On failure the organization is unchanged.
    bool set(
      const string_view s,
      const TagCodes& organizations);

    bool empty() const;

    string str() const;

    auto operator <=> (const Organization&) const = default;
};
