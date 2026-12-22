/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;


// A title before a player's given names: Dr., Capt, Baron, Count or
// Lady.  Some are only used in certain countries.  A default
// PlayerTitle is empty.

class PlayerTitle
{
  private:

    enum class Kind : unsigned
    {
      NONE, DOCTOR, CAPTAIN, BARON, COUNT, LADY
    };

    Kind kind = Kind::NONE;

  public:

    // Dr., Capt, Baron, Count or Lady.  On failure the title is
    // unchanged.
    bool set(const string_view s);

    bool empty() const;

    // True if the title is used in the country (a three-letter code
    // such as SWE), or if it is empty.
    bool validFor(const string& country) const;

    // As written, or empty.
    string str() const;

    auto operator <=> (const PlayerTitle&) const = default;
};
