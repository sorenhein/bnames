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

using namespace std;

class TagCodes;
class FileErrors;
struct TagLine;
struct TagRules;


// One player of the EBL file, read from a block of tag lines.
// Countries are three-letter codes as in the first column of
// countries.txt (e.g. NLD), not names or WBF codes.

class Player
{
  private:

    unsigned playerEBL = 0;             // EBL (mandatory, hash key)
    PlayerName playerName;              // NAME (mandatory)
    string playerCountry;               // COUNTRY (mandatory), code
    PlayerGender playerGender;          // GENDER (mandatory): M, F or ?

    vector<string> playerCountriesOld;  // COUNTRY_DEPRECATED (may repeat)

    WBFNumber playerWBF;                // WBF, e.g. NED1234 -> NLD, "1234"
    WBFNumber playerWBFOld;             // WBF_DEPRECATED

    // Years are in [1900, 2030], or 0 if absent.
    unsigned playerBirth = 0;           // BIRTH_EXACT
    unsigned playerDeath = 0;           // DEATH_EXACT

    unsigned playerActiveFrom = 0;      // Earliest TOURNAMENT year
    unsigned playerActiveTo = 0;        // Latest TOURNAMENT year

    vector<unsigned> playerEBLOld;      // From EBL / EBL_PREFERRED blocks

    // What the tag parsers need besides the line.
    struct Context
    {
      const TagCodes& countries;
      FileErrors& errors;
    };

    // One parser per tag.  The tags with a parser are the known ones.
    using TagParser = bool (Player::*)(
      const TagLine& tl,
      const Context& ctx);

    static const unordered_map<string_view, TagParser> tagParsers;

    // The tags are those with a parser.
    static const TagRules& rules();

    bool countryCode(
      const TagLine& tl,
      const Context& ctx,
      string& code) const;

    bool setWBF(
      const TagLine& tl,
      const Context& ctx,
      WBFNumber& wbf) const;

    bool parseName(const TagLine& tl, const Context& ctx);

    bool parseCountry(const TagLine& tl, const Context& ctx);

    bool parseCountryOld(const TagLine& tl, const Context& ctx);

    bool parseEBL(const TagLine& tl, const Context& ctx);

    bool parseWBF(const TagLine& tl, const Context& ctx);

    bool parseWBFOld(const TagLine& tl, const Context& ctx);

    bool parseGender(const TagLine& tl, const Context& ctx);

    bool parseBirth(const TagLine& tl, const Context& ctx);

    bool parseDeath(const TagLine& tl, const Context& ctx);

    bool parseTournament(const TagLine& tl, const Context& ctx);


  public:

    // Reads the tag lines of one block, with line numbers from
    // firstLineNo.  Errors are reported, and then false.
    bool read(
      const vector<string_view>& lines,
      const size_t firstLineNo,
      const TagCodes& countries,
      FileErrors& errors);

    // An old number that this player's number replaced (EBL_PREFERRED).
    void addOldEBL(const unsigned ebl);

    unsigned ebl() const;
    const PlayerName& name() const;
    const string& country() const;
    const PlayerGender& gender() const;

    const vector<string>& countriesOld() const;

    const WBFNumber& wbf() const;
    const WBFNumber& wbfOld() const;

    // 0 if absent.
    unsigned birth() const;
    unsigned death() const;
    unsigned activeFrom() const;
    unsigned activeTo() const;

    const vector<unsigned>& eblOld() const;
};
