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


// A calendar date.  A default Date is empty and sorts before all others.

class Date
{
  private:

    // In this order, so that the default comparison is chronological.
    unsigned yearNo = 0;
    unsigned monthNo = 0;
    unsigned dayNo = 0;

  public:

    // YYYY-MM-DD, a real date with the year in [YEAR_MIN, YEAR_MAX].
    // On failure the date is unchanged.
    bool set(const string_view s);

    bool empty() const;

    unsigned year() const;
    unsigned month() const;
    unsigned day() const;

    // YYYY-MM-DD, or empty.
    string str() const;

    auto operator <=> (const Date&) const = default;
};
