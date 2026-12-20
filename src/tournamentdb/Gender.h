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


// The GENDER of a tournament.  Genders sort as Open, Men, Women, Mixed.
// A default Gender is empty and sorts first.

class Gender
{
  private:

    enum class Kind : unsigned
    {
      NONE, OPEN, MEN, WOMEN, MIXED
    };

    Kind kind = Kind::NONE;

  public:

    // False for an unknown gender.  On failure the gender is unchanged.
    bool set(const string_view s);

    bool empty() const;

    string str() const;

    auto operator <=> (const Gender&) const = default;
};
