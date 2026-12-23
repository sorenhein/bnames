/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;


// The generation after a player's surname: Jr., Sr., II, III or IV.
// A default PlayerDynast is empty.

class PlayerDynast
{
  private:

    enum class Kind : unsigned
    {
      NONE, JUNIOR, SENIOR, SECOND, THIRD, FOURTH
    };

    Kind kind = Kind::NONE;

  public:

    // Jr., Sr., II, III or IV, as in the EBL file.  On failure the
    // dynast is unchanged.
    bool set(const string_view s);

    // True for the key of one in any spelling: jr, sr, ii, iii, iv,
    // as in JR or Jr.
    static bool isKey(const string_view key);

    // From such a key.  On failure the dynast is unchanged.
    bool setKey(const string_view key);

    bool empty() const;

    // As in the EBL file, or empty.
    string str() const;

    auto operator <=> (const PlayerDynast&) const = default;
};
