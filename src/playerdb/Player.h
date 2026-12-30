/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <array>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>

#include "PlayerName.h"
#include "NBONumber.h"
#include "PlayerGender.h"
#include "PlayerYears.h"
#include "WBFRanking.h"

using namespace std;

class TagCodes;
class FileErrors;
struct TagLine;
struct TagRules;


// One player of the WBF file, read from a block of tag lines.
// Countries are three-letter codes as in the first column of
// countries.txt (e.g. NLD), not names or WBF codes.

class Player
{
  private:

    unsigned playerWBF = 0;             // WBF (mandatory, hash key)
    PlayerName playerName;              // NAME (mandatory)

    // NAME_DISPLAY: the name as it should be shown, if NAME is not
    // that (optional).  Read and kept, not used yet.
    string playerNameDisplay;
    string playerCountry;               // COUNTRY (mandatory), code
    PlayerGender playerGender;          // GENDER (mandatory): M, F or ?

    vector<string> playerCountriesOld;  // COUNTRY_DEPRECATED (may repeat)

    NBONumber playerNBO;                // NBO, e.g. NED1234 -> NLD, "1234"
    vector<NBONumber> playerNBOMore;    // More NBO lines, kept and flagged
    NBONumber playerNBOOld;             // NBO_DEPRECATED

    // NBO_RANK, e.g. ZIM3: the place in a ranked national list that
    // has no member numbers.  Not a member number, but it identifies
    // the list entry, and it says how strong the player is.  At most
    // one per country.
    vector<NBONumber> playerNBORanks;

    // NBO_INDEX, e.g. UGA5: the index of the entry in a national list
    // that has neither member numbers nor ranks.  Only an identifier.
    // At most one per country.
    vector<NBONumber> playerNBOIndices;

    // BIRTH_EXACT, DEATH_EXACT, DECEASED and the WBF_ACTIVE years.
    PlayerYears playerYears;

    // WBF_ACTIVE: the playing years on the WBF pages, clustered into
    // ranges with the number of tournaments in each, e.g.
    // "WBF_ACTIVE 1984 (1), 1993-2017 (26)".  At most one line.  The
    // first and last years go into playerYears.
    struct ActiveRange
    {
      unsigned first;
      unsigned last;
      unsigned count;
    };
    vector<ActiveRange> playerActive;

    // WBF_PARTNERS: the partners in pairs events on the WBF pages, by
    // WBF number with the number of tournaments together, e.g.
    // "WBF_PARTNERS 12345 (4), 678 (1)".  May repeat when the list is
    // long.  Read and kept, not used yet.
    vector<pair<unsigned, unsigned>> playerPartners;

    // WBF_CAPS_OPEN, _JUNIORS, _SENIORS, _WOMEN and _MIXED: the national
    // teams on the WBF pages, by country name with the number of
    // tournaments, e.g. "WBF_CAPS_OPEN Denmark (9), Sweden (1)".  The
    // names are not checked against the countries, as some no longer
    // exist (USSR).  WBF_TEAMS: the other teams, e.g. "WBF_TEAMS
    // Winners (9), Fun Team (3)".  All may repeat when the list is
    // long.  Read and kept, not used yet.
    enum CapCategory
    {
      CAPS_OPEN = 0,
      CAPS_JUNIORS = 1,
      CAPS_SENIORS = 2,
      CAPS_WOMEN = 3,
      CAPS_MIXED = 4,
      NUM_CAP_CATEGORIES = 5
    };
    array<vector<pair<string, unsigned>>, NUM_CAP_CATEGORIES> playerCaps;
    vector<pair<string, unsigned>> playerTeams;

    // WBF_OPEN, WBF_MIXED, WBF_SENIOR and WBF_WOMEN, by RankingList.
    array<WBFRanking, NUM_RANKING_LISTS> playerRankings;

    // Old WBF numbers: WBF_DEPRECATED (the page still exists, with a
    // name and perhaps some numbers) and WBF_DELETED (the page no longer
    // exists).  Both tags may repeat; the deleted ones are also listed
    // apart.
    vector<unsigned> playerWBFOld;
    vector<unsigned> playerWBFDeleted;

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

    bool setNBO(
      const TagLine& tl,
      const Context& ctx,
      NBONumber& nbo) const;

    bool parseName(const TagLine& tl, const Context& ctx);

    bool parseNameDisplay(const TagLine& tl, const Context& ctx);

    bool parseCountry(const TagLine& tl, const Context& ctx);

    bool parseCountryOld(const TagLine& tl, const Context& ctx);

    bool parseWBF(const TagLine& tl, const Context& ctx);

    bool parseNBO(const TagLine& tl, const Context& ctx);

    bool parseNBOOld(const TagLine& tl, const Context& ctx);
    bool parseNBORank(const TagLine& tl, const Context& ctx);
    bool parseNBOIndex(const TagLine& tl, const Context& ctx);

    // An NBO code and a positive number, as NBO_RANK and NBO_INDEX
    // have them, added to the list unless its country is already there.
    bool setPosition(
      const TagLine& tl,
      const Context& ctx,
      vector<NBONumber>& list) const;
    bool parseWBFOld(const TagLine& tl, const Context& ctx);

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

    bool parseDeceased(const TagLine& tl, const Context& ctx);

    bool parseActive(const TagLine& tl, const Context& ctx);
    bool parsePartners(const TagLine& tl, const Context& ctx);
    bool parseCounted(
      const TagLine& tl,
      const Context& ctx,
      const string& what,
      vector<pair<string, unsigned>>& entries);
    bool parseCaps(const TagLine& tl, const Context& ctx);
    bool parseTeams(const TagLine& tl, const Context& ctx);
    bool parseRanking(const TagLine& tl, const Context& ctx);
    bool parseIgnored(const TagLine& tl, const Context& ctx);


  public:

    // Reads the tag lines of one block, with line numbers from
    // firstLineNo.  Errors are reported, and then false.
    bool read(
      const vector<string_view>& lines,
      const size_t firstLineNo,
      const TagCodes& countries,
      FileErrors& errors);

    unsigned wbf() const;
    const PlayerName& name() const;

    // NAME_DISPLAY as written, or empty.
    const string& nameDisplay() const;
    const string& country() const;
    const PlayerGender& gender() const;

    const vector<string>& countriesOld() const;

    // The first NBO number, and all of them: a player who moved may
    // have one of each country until one is deprecated.
    const NBONumber& nbo() const;
    vector<NBONumber> nboAll() const;
    const NBONumber& nboOld() const;

    // The NBO_RANK lines, and the one of a country (empty if none).
    // Its member number is the rank.
    const vector<NBONumber>& nboRanks() const;
    const NBONumber& nboRank(const string& country) const;

    // The NBO_INDEX lines, and the one of a country (empty if none).
    // Its member number is the index.
    const vector<NBONumber>& nboIndices() const;
    const NBONumber& nboIndex(const string& country) const;

    const PlayerYears& years() const;

    // The player's place in a WBF ranking, empty if not in it.
    const WBFRanking& ranking(const RankingList list) const;

    // Old numbers that this player's number replaced (WBF_DEPRECATED
    // and WBF_DELETED).
    const vector<unsigned>& wbfOld() const;

    // Whether an old number is a WBF_DELETED one.
    bool wbfDeleted(const unsigned wbf) const;
};
