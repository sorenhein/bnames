/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <vector>

#include "NameMatch.h"
#include "../playerdb/PlayerDynast.h"
#include "PlayerIndex.h"

using namespace std;


// A result name to find in the WBF file without its WBF number, with
// what its place says about the player.

struct SearchQuery
{
  string name;                        // As written in the results
  string country;                     // Code, or "" if unknown
  unsigned year = 0;                  // Of the tournament, or 0
  bool women = false;                 // A women's event
};


// A player that fits the name, with how well.

struct SearchHit
{
  PlayerIndex::Id id;
  NameMatch match;                    // compareNames with the query
  unsigned score;                     // Sum of penalties, 0 is perfect
};


// UNIQUE if the second-best hit scores at least MARGIN worse than the
// best, or there is only one; AMBIGUOUS if several are within MARGIN
// of the best; NONE if no player fits.

enum class SearchOutcome
{
  UNIQUE,
  AMBIGUOUS,
  NONE
};


struct SearchResult
{
  SearchOutcome outcome = SearchOutcome::NONE;
  vector<SearchHit> hits;             // Best first, at most MAX_HITS
  size_t numCandidates = 0;           // Graded with compareNames
  bool fuzzySurname = false;          // Surname keys a few edits away
  bool givenOnly = false;             // No surname hit, given names used
};


// Finds a name in the index, in up to three rounds:
// 1. The players with an exact hit on a surname key of any word of the
//    name, or of two neighboring words run together (DE MEL).
// 2. Without an exact match, the players of surname keys a few edits
//    from a word in capitals, found by letter counts (MESIKA, MSIKA).
// 3. Still nothing: the players with an exact hit on a given name.
// Later rounds only run when earlier ones fall short, so most names
// cost a handful of compareNames calls.  A candidate who was dead by
// the year of the tournament is left out.  Each candidate that is not a
// MISMATCH is scored (see the weights in NameSearch.cpp) with the
// match, the dynast (Jr., Sr. ...), the country, the active years and
// the gender, and the hits are
// sorted by score, then by WBF order.

class NameSearch
{
  private:

    const PlayerIndex& index;

    unsigned score(
      const SearchQuery& query,
      const PlayerDynast& queryDynast,
      const Player& player,
      const NameMatch& match) const;

    struct State;

    // Grades the players not graded before and keeps the hits.
    void grade(
      State& st,
      const vector<PlayerIndex::Id>& ids) const;

    // The three rounds (see above).
    void exactSurnames(State& st) const;
    void closeSurnames(State& st) const;
    void givenNames(State& st) const;

    // Sorts and cuts the hits, and sets the outcome.
    static void finish(SearchResult& result);

    // Adds the players of the surname keys within allowedEdits of key,
    // found by letter counts first.  False if there are none.
    bool nearSurnames(
      const string& key,
      vector<PlayerIndex::Id>& ids) const;


  public:

    // A hit is as good as the best one if it scores less than this
    // much worse.
    static const unsigned MARGIN = 2;

    static const size_t MAX_HITS = 5;

    explicit NameSearch(const PlayerIndex& playerIndex);

    SearchResult find(const SearchQuery& query) const;
};


string outcomeStr(const SearchOutcome outcome);
