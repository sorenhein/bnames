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

#include "PlayerName.h"
#include "WBFNumber.h"
#include "PlayerGender.h"
#include "../util/FileErrors.h"

using namespace std;

struct Options;
class TagCodes;


// All countries and NBOs are three-letter codes as in the first
// column of countries.txt (e.g. NLD), not names or WBF codes.

struct Player
{
  unsigned ebl = 0;                   // EBL (mandatory, hash key)
  PlayerName name;                    // NAME (mandatory)
  string country;                     // COUNTRY (mandatory), code
  PlayerGender gender;                // GENDER (mandatory): M, F or ?

  PlayerName namePreferred;           // NAME_PREFERRED
  vector<PlayerName> namesDeprecated; // NAME_DEPRECATED (may repeat)
  vector<string> countriesDeprecated; // COUNTRY_DEPRECATED codes (may repeat)

  WBFNumber wbf;                      // WBF, e.g. NED1234 -> NLD, "1234"
  WBFNumber wbfDeprecated;            // WBF_DEPRECATED

  // Years are in [1900, 2030], or 0 if absent.
  unsigned birth = 0;                 // BIRTH_EXACT
  unsigned death = 0;                 // DEATH_EXACT

  unsigned activeFrom = 0;            // Earliest TOURNAMENT year
  unsigned activeTo = 0;              // Latest TOURNAMENT year

  vector<unsigned> eblDeprecated;     // From EBL / EBL_PREFERRED blocks
};


struct TagLine;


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

    bool countryCode(
      const TagLine& tl,
      string& code) const;

    bool setName(
      const TagLine& tl,
      PlayerName& name) const;

    bool setWBF(
      const TagLine& tl,
      WBFNumber& wbf) const;

    // One parser per tag.  The tags with a parser are the known ones.
    using TagParser = bool (PlayerDB::*)(
      const TagLine& tl,
      Player& player) const;

    static const unordered_map<string_view, TagParser> tagParsers;

    bool parseName(const TagLine& tl, Player& player) const;

    bool parseNamePreferred(const TagLine& tl, Player& player) const;

    bool parseNameDeprecated(const TagLine& tl, Player& player) const;

    bool parseCountry(const TagLine& tl, Player& player) const;

    bool parseCountryDeprecated(const TagLine& tl, Player& player) const;

    bool parseEBL(const TagLine& tl, Player& player) const;

    bool parseWBF(const TagLine& tl, Player& player) const;

    bool parseWBFDeprecated(const TagLine& tl, Player& player) const;

    bool parseGender(const TagLine& tl, Player& player) const;

    bool parseBirth(const TagLine& tl, Player& player) const;

    bool parseDeath(const TagLine& tl, Player& player) const;

    bool parseTournament(const TagLine& tl, Player& player) const;

    bool parsePlayer(
      const vector<string_view>& lines,
      const size_t firstLineNo,
      Player& player) const;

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
