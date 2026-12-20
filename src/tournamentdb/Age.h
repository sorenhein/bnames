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


// The AGE of a tournament.  Ages sort as Open, Seniors, Oxx, Juniors,
// Uxx, Schools, Kids, with Oxx and Uxx by number (U16 before U21).
// A default Age is empty and sorts first.

class Age
{
  private:

    enum class Kind : unsigned
    {
      NONE, OPEN, SENIORS, OVER, JUNIORS, UNDER, SCHOOLS, KIDS
    };

    // In this order, so that the default comparison is the sort order.
    Kind kind = Kind::NONE;
    unsigned limit = 0;                 // xx in Oxx and Uxx

  public:

    // False for an unknown age.  On failure the age is unchanged.
    bool set(const string_view s);

    bool empty() const;

    string str() const;

    auto operator <=> (const Age&) const = default;
};
