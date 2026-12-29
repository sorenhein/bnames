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
class PlayerIndex;
class NationalDB;
class NationalPlayer;


// The players of the WBF file that belong to a country, by COUNTRY,
// COUNTRY_DEPRECATED or the code of an NBO number (also a placeholder
// such as GER&500057), checked against the country's national list,
// whose IDs are the NBO member numbers (see Kind below).  A list
// without member numbers may have a rank or an index field instead:
// then the NBO_RANK of the player (ZIM3) points to the list entry of
// that rank, and the NBO_INDEX (UGA5) to the entry of that index, in
// the same way as a member number.  Nothing is changed: the report
// flags what to look at.
//
// To suggest an entry when the number fails, the candidates by name
// in the list are those that share a surname key with
// the WBF name (the whole surname with and without particles, each
// surname word and each piece of a hyphenated one), or failing any
// fit, those whose surname key is a few edits away.  Each candidate is
// compared with compareNames, and the fits are ranked by grade, then
// letter edits, initials, missing given names and partial surnames.
// The best fit is unique if no other ranks the same.
//
// The reverse (runReverse): the list's players whose entry is no WBF
// player's NBO number (or NBO_RANK or NBO_INDEX) are searched in the
// WBF file with NameSearch.  To keep only good ideas, a pair is kept
// if the search finds a unique best player whose name fits exactly (no
// edits, initials or missing given names), that player's name fits
// exactly one entry of the list, and the genders do not contradict.
// The pairs are split into players with the country (COUNTRY or
// COUNTRY_DEPRECATED, so the entry gives their NBO number) and players
// of other countries (maybe members for a while).  The
// pairs whose player has another NBO number of the country are listed
// apart: one person with two IDs in the list?

class NationalMatch
{
  private:

    struct Fit
    {
      size_t index;                   // Into the national players
      NameMatch match;
    };

    // (1) The country (COUNTRY or COUNTRY_DEPRECATED) and an NBO number
    // of it (NBO or NBO_DEPRECATED, else NBO_RANK, else NBO_INDEX): the
    // name must fit the entry of the number.  (2) Only the country, or
    // an NBO placeholder of it: matched by name.  (3) Only an NBO
    // number (or placeholder) of the country: should not happen.
    enum class Kind
    {
      BOTH,
      COUNTRY_ONLY,
      NBO_ONLY
    };

    // How a player with only the country fits the list by name.
    enum class ByName
    {
      EXACT,                          // One best fit, a perfect one
      INEXACT,                        // One best fit, not perfect
      TIED,                           // Several best fits
      NONE
    };

    // What points to the player's list entry.
    enum class Key
    {
      NBO,                            // The ID: a member number
      RANK,                           // The rank: NBO_RANK
      INDEX                           // The index: NBO_INDEX
    };

    struct KeyRef
    {
      Key key = Key::NBO;
      string no;                      // "" if none
    };

    static constexpr size_t NO_INDEX = static_cast<size_t>(-1);

    struct Entry
    {
      const Player * player;
      Kind kind = Kind::COUNTRY_ONLY;

      string nboNo;                   // Member number, rank or index
      Key key = Key::NBO;             // Which of them
      size_t nboIndex = NO_INDEX;     // Its entry in the list, if any
      NameMatch nboMatch;             // The name with that entry

      // By name, only if the number does not give a fitting entry.
      vector<Fit> fits;               // Best first
      size_t numBest = 0;             // Fits that rank as the best
      bool fuzzySurname = false;      // Found only a few edits away
    };

    // A pair from the reverse search.
    struct Reverse
    {
      size_t index;                   // Into the national players
      const Player * player;
      bool hasCountry;                // COUNTRY or COUNTRY_DEPRECATED
      bool otherID = false;           // The player has another NBO
                                      // number of the country
      size_t wbfSurnames;             // WBF players with the surname key
      size_t listSurnames;            // List players with it
    };

    vector<Reverse> reverses;

    // Pairs that would be kept, but the genders contradict.
    vector<Reverse> reverseGenders;

    // Why the others were left out.
    struct ReverseCounts
    {
      size_t searched = 0;            // Not linked, with a name
      size_t linked = 0;              // The ID is a WBF player's NBO
      size_t noName = 0;
      size_t none = 0;                // The search finds nobody
      size_t tied = 0;
      size_t notExact = 0;            // The best fit is not exact
      size_t hasNBO = 0;              // The player has an NBO number
                                      // of the country already
      size_t listTwins = 0;           // The player's name fits several
      size_t gender = 0;              // Genders contradict
      size_t notNew = 0;              // Kept, but not a new player
    };

    ReverseCounts revCounts;

    string country;                   // E.g. DEU
    const NationalDB * national = nullptr;

    vector<Entry> entries;            // In WBF order

    // With a file of new players (-E), only they are entries; the
    // others of the country still link their list entries.
    const PlayerDB * wbfDB = nullptr;
    vector<const Player *> others;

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

    static ByName byName(const Entry& entry);

    // "ID 123", or "rank 5", "index 5" or "line 7" if the list has
    // no IDs.
    string listLabel(const NationalPlayer& np) const;

    string nationalStr(const size_t index) const;

    // The member number of the player's NBO number of the country, or
    // "" if none: NBO first, then NBO_DEPRECATED.
    string nboNumber(const Player& player) const;

    // The player's key of the country: the NBO number, else the
    // NBO_RANK, else the NBO_INDEX; no is "" if none.
    KeyRef ownKey(const Player& player) const;

    // The list entry of a key, or nullptr.
    const NationalPlayer * lookup(
      const string& no,
      const Key key) const;

    // The index of the player's own list entry by ownKey, or NO_INDEX.
    size_t ownIndex(const Player& player) const;

    // "NBO", "NBO_RANK" or "NBO_INDEX".
    static string keyTag(const Key key);

    // "an ID", "a rank" or "an index".
    static string keyWhat(const Key key);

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

    // After run: the list's players searched in the WBF file (see
    // above).
    void runReverse(const PlayerIndex& index);

    string reverseSummary() const;

    bool writeReverse(const string& fname) const;
};
