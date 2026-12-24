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
#include "PlayerYears.h"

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
    vector<WBFNumber> playerWBFMore;    // More WBF lines, kept and flagged
    WBFNumber playerWBFOld;             // WBF_DEPRECATED

    // BIRTH_EXACT, DEATH_EXACT and the TOURNAMENT years.
    PlayerYears playerYears;

    vector<unsigned> playerEBLOld;      // EBL_DEPRECATED (may repeat)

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
    bool parseEBLOld(const TagLine& tl, const Context& ctx);

    bool parseGender(const TagLine& tl, const Context& ctx);

    // A year from yearText for the setter of PlayerYears, with badYear
    // as the error if it is not a year.
    using YearSetter = bool (PlayerYears::*)(const unsigned, string&);
    bool addYear(
      const TagLine& tl,
      const Context& ctx,
      const string_view yearText,
      const string& badYear,
      YearSetter setter);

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

    unsigned ebl() const;
    const PlayerName& name() const;
    const string& country() const;
    const PlayerGender& gender() const;

    const vector<string>& countriesOld() const;

    // The first WBF number, and all of them: a player who moved may
    // have one of each country until one is deprecated.
    const WBFNumber& wbf() const;
    vector<WBFNumber> wbfAll() const;
    const WBFNumber& wbfOld() const;

    const PlayerYears& years() const;

    // Old numbers that this player's number replaced.
    const vector<unsigned>& eblOld() const;
};
