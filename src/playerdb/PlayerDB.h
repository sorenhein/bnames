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

#include "../util/FileErrors.h"

using namespace std;

struct Options;
class TagCodes;


// All countries and NBOs are three-letter codes as in the first
// column of countries.txt (e.g. NLD), not names or WBF codes.

struct Player
{
  unsigned ebl = 0;                   // EBL (mandatory, hash key)
  string name;                        // NAME (mandatory)
  string country;                     // COUNTRY (mandatory), code
  char gender = 0;                    // GENDER (mandatory): M, F or ?

  string namePreferred;               // NAME_PREFERRED
  vector<string> namesDeprecated;     // NAME_DEPRECATED (may repeat)
  vector<string> countriesDeprecated; // COUNTRY_DEPRECATED codes (may repeat)

  // From WBF, e.g. NED1234 -> NLD and "1234".  Both are empty if
  // there is no WBF line or it is a placeholder such as EGY&500004.
  string nbo;                         // Code for the WBF prefix
  string nboMemberNo;                 // The rest, leading 0s dropped
                                      // if all digits

  // The same from WBF_DEPRECATED.
  string nboDeprecated;
  string nboMemberNoDeprecated;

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

    // Country table (code, dir, display), set while reading.
    const TagCodes * countries = nullptr;

    // Reporting an error does not change the database.
    mutable FileErrors errors{"EBL file"};

    bool countryCode(
      const TagLine& tl,
      string& code) const;

    bool splitWBF(
      const TagLine& tl,
      string& nbo,
      string& memberNo) const;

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

    bool readEBL(
      const Options& options,
      const TagCodes& countryCodes);
};
