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


// The GENDER of a player in the EBL file: M, F or ? (unknown).  Not
// the same as a tournament's Gender (Open, Men, Women, Mixed).
// A default PlayerGender is empty.

class PlayerGender
{
  private:

    enum class Kind : unsigned
    {
      NONE, MALE, FEMALE, UNKNOWN
    };

    Kind kind = Kind::NONE;

  public:

    // M, F or ?.  On failure the gender is unchanged.
    bool set(const string_view s);

    bool empty() const;

    bool isMale() const;
    bool isFemale() const;

    // M, F, ? or empty.
    string str() const;

    auto operator <=> (const PlayerGender&) const = default;
};
