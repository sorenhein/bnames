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


struct PlayerSeen;
struct LineRef;


class PlayerDB
{
  private:

    unordered_map<unsigned, Player> players;

    // Country table (code, dir, display), set while reading.
    const TagCodes * countries = nullptr;

    bool countryCode(
      const string_view value,
      const LineRef& ref,
      string& code) const;

    bool splitWBF(
      const string_view value,
      const LineRef& ref,
      string& nbo,
      string& memberNo) const;

    // One parser per tag.  value is the text after the tag.
    using TagParser = bool (PlayerDB::*)(
      const string_view value,
      const LineRef& ref,
      Player& player,
      PlayerSeen& seen) const;

    static const unordered_map<string_view, TagParser> tagParsers;

    bool parseName(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseNamePreferred(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseNameDeprecated(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseCountry(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseCountryDeprecated(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseEBL(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseWBF(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseWBFDeprecated(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseGender(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseBirth(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseDeath(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

    bool parseTournament(const string_view value, const LineRef& ref,
      Player& player, PlayerSeen& seen) const;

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
