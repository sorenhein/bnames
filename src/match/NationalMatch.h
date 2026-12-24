/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "NameMatch.h"

using namespace std;

class Player;
class PlayerDB;
class NationalDB;
class NationalPlayer;


// The players of the EBL file that belong to a country, by COUNTRY,
// COUNTRY_DEPRECATED or the code of a WBF number (also a placeholder
// such as GER&500057), checked against the country's national list,
// whose IDs are the WBF member numbers (see Kind below).  Nothing is
// changed: the report flags what to look at.
//
// To suggest an entry when the number fails, the candidates by name
// in the list are those that share a surname key with
// the EBL name (the whole surname with and without particles, each
// surname word and each piece of a hyphenated one), or failing any
// fit, those whose surname key is a few edits away.  Each candidate is
// compared with compareNames, and the fits are ranked by grade, then
// letter edits, initials, missing given names and partial surnames.
// The best fit is unique if no other ranks the same.

class NationalMatch
{
  private:

    struct Fit
    {
      size_t index;                   // Into the national players
      NameMatch match;
    };

    // (1) The country (COUNTRY or COUNTRY_DEPRECATED) and a WBF number
    // of it (WBF or WBF_DEPRECATED): the name must fit the entry of the
    // number.  (2) Only the
    // country, or a WBF placeholder of it: not matched.  (3) Only a WBF
    // number (or placeholder) of the country: should not happen.
    enum class Kind
    {
      BOTH,
      COUNTRY_ONLY,
      WBF_ONLY
    };

    static constexpr size_t NO_INDEX = static_cast<size_t>(-1);

    struct Entry
    {
      const Player * player;
      Kind kind = Kind::COUNTRY_ONLY;

      string wbfNo;                   // Member number, or ""
      size_t wbfIndex = NO_INDEX;     // Its entry in the list, if any
      NameMatch wbfMatch;             // The name with that entry

      // By name, only if the number does not give a fitting entry.
      vector<Fit> fits;               // Best first
      size_t numBest = 0;             // Fits that rank as the best
      bool fuzzySurname = false;      // Found only a few edits away
    };

    string country;                   // E.g. DEU
    const NationalDB * national = nullptr;

    vector<Entry> entries;            // In EBL order

    // National players by surname key.
    unordered_map<string, vector<size_t>> bySurname;

    void index();

    // The name in the national list as "Given SURNAME", for
    // compareNames, with umlauts as two letters or one (ü as ue or u).
    static string queryName(
      const NationalPlayer& np,
      const bool shortUmlauts);

    // compareNames with both forms of the list's name (see queryName),
    // the better one; if neither fits and the list's name has
    // alternatives, the other way round.
    static NameMatch fitName(
      const PlayerName& name,
      const NationalPlayer& np);

    void findFits(Entry& entry) const;

    string nationalStr(const size_t index) const;

    // The member number of the player's WBF number of the country, or
    // "" if none: WBF first, then WBF_DEPRECATED.
    string wbfNumber(const Player& player) const;

    void writeEntry(
      ofstream& out,
      const Entry& entry,
      const size_t maxFits) const;


  public:

    void run(
      const PlayerDB& playerDB,
      const NationalDB& nationalDB,
      const string& countryCode);

    // Counts, one line each.
    string summary() const;

    bool write(const string& fname) const;
};
