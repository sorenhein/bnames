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


// The year part of a tournament's key: 2012, a season 2012-13 (or
// 1999-2000), and perhaps a letter, 2012A, when several tournaments
// share a name and year.  A default TournamentYear is empty.

class TournamentYear
{
  private:

    // In this order, so that the default comparison is chronological.
    unsigned firstYear = 0;
    unsigned lastYear = 0;              // Same as firstYear unless a season
    char letter = 0;                    // 0 if none

  public:

    // YEAR as written: 2012, 2012F with a letter already given, or a
    // season as str() writes it, 2012-13 or 1999-2000.
    // On failure the year is unchanged.
    bool set(const string_view s);

    // From the years of the stages or dates.  last must be first or
    // first + 1.  On failure the year is unchanged.
    bool setSpan(
      const unsigned first,
      const unsigned last);

    void setLetter(const char c);

    bool empty() const;
    bool hasLetter() const;

    unsigned first() const;
    unsigned last() const;

    // 2012, 2012-13, 1999-2000, 2012A.
    string str() const;

    auto operator <=> (const TournamentYear&) const = default;
};
