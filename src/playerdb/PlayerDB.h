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
#include <unordered_set>

#include "Player.h"
#include "../util/FileErrors.h"

using namespace std;

struct Options;
class TagCodes;


class PlayerDB
{
  private:

    unordered_map<unsigned, Player> players;

    // Old WBF numbers to the ones that replaced them
    // (WBF_DEPRECATED or WBF_DELETED of the player with the new number).
    unordered_map<unsigned, unsigned> deprecated;

    // The players of the second WBF file (-E), if any.
    unordered_set<unsigned> newPlayers;

    // Country table (code, dir, display), set while reading.
    const TagCodes * countries = nullptr;

    // Reporting an error does not change the database.
    mutable FileErrors errors{"WBF file"};

    // After reading: each old number belongs to one player and is
    // not itself a player.
    void indexDeprecated();

    bool processBlock(
      const vector<string_view>& lines,
      const size_t firstLineNo,
      const bool isNew);

    bool readFile(
      const string& fname,
      const string& label,
      const bool isNew);


  public:

    PlayerDB();

    void reset();

    size_t size() const;

    // All players by WBF number.
    const unordered_map<unsigned, Player>& list() const;

    // The player with this WBF number, or with it as an old number
    // (WBF_DEPRECATED or WBF_DELETED), in which case old is set.
    // nullptr if neither.
    const Player * find(
      const unsigned wbf,
      bool& old) const;

    // The WBF file and then, if set, the file of new players.
    bool readWBF(
      const Options& options,
      const TagCodes& countryCodes);

    // True if there is a file of new players.
    bool hasNew() const;

    // True if the player comes from the file of new players.
    bool isNew(const unsigned wbf) const;
};
