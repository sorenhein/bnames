/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>

using namespace std;


// What is known about the years of a player's life: the birth and
// death years as ranges of possible years, and the range of years in
// which the player is known to have played.  Each fact narrows the
// ranges, and the ranges stay consistent with each other:
//
// - a player is born no later than they die;
// - a player who plays in a year was born by then and died no earlier;
// - a player of age a to b in year y was born in [y-b-1, y-a], as the
//   birthday may fall before or after the event.
//
// So a tournament in 2005 says the player was alive in 2005, and a
// U26 event in 2005 (ages up to 25, say) then bounds the birth year
// from below.  A fact that contradicts the earlier ones changes
// nothing and is refused with a reason.  Years are 0 when unknown.

class PlayerYears
{
  private:

    // A closed range of possible years, 0 for an open end.
    struct Range
    {
      unsigned lo = 0;
      unsigned hi = 0;

      bool exact() const;
      string str() const;
    };

    Range birthRange;
    Range deathRange;

    unsigned activeFrom = 0;            // Earliest year played
    unsigned activeTo = 0;              // Latest year played

    // Narrows the ranges to the bounds, then makes them consistent.
    // False and unchanged if they become empty.
    bool narrow(
      const Range& birth,
      const Range& death,
      string& error);


  public:

    // The exact year of birth or death (BIRTH_EXACT, DEATH_EXACT).
    bool setBirth(
      const unsigned year,
      string& error);

    bool setDeath(
      const unsigned year,
      string& error);

    // Dead as of this year, with the year of death unknown
    // (DECEASED): died no later than it.
    bool setDeadBy(
      const unsigned year,
      string& error);

    // Played in this year (from WBF_ACTIVE).
    bool addActive(
      const unsigned year,
      string& error);

    // Was between minAge and maxAge years old in this year.  0 for
    // maxAge is no upper limit.
    bool addAge(
      const unsigned year,
      const unsigned minAge,
      const unsigned maxAge,
      string& error);

    // 0 if unknown.
    unsigned birthEarliest() const;
    unsigned birthLatest() const;
    unsigned deathEarliest() const;
    unsigned deathLatest() const;
    unsigned playedFrom() const;
    unsigned playedTo() const;

    // The exact years, or 0 if not known exactly.
    unsigned birth() const;
    unsigned death() const;

    // E.g. "born 1950-1960, died -, played 1990-2005".
    string str() const;
};
