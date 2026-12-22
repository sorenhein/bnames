/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>

#include "Player.h"
#include "../util/FileErrors.h"

using namespace std;

struct Options;
class TagCodes;


class PlayerDB
{
  private:

    unordered_map<unsigned, Player> players;

    // Old EBL numbers to the ones that replaced them (EBL_PREFERRED).
    unordered_map<unsigned, unsigned> preferred;

    // Country table (code, dir, display), set while reading.
    const TagCodes * countries = nullptr;

    // Reporting an error does not change the database.
    mutable FileErrors errors{"EBL file"};

    bool applyPreferred(
      const vector<string_view>& lines,
      const size_t firstLineNo);

    bool processBlock(
      const vector<string_view>& lines,
      const size_t firstLineNo);


  public:

    PlayerDB();

    void reset();

    size_t size() const;

    // All players by EBL number.
    const unordered_map<unsigned, Player>& list() const;

    // The player with this EBL number, or with a number that replaced
    // it, in which case old is set.  nullptr if neither.
    const Player * find(
      const unsigned ebl,
      bool& old) const;

    bool readEBL(
      const Options& options,
      const TagCodes& countryCodes);
};
