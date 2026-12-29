/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "NameSearch.h"

using namespace std;

class ResultsDB;
class PlayerDB;
class TagCodes;


// Tests NameSearch on the result names that come with a WBF number:
// each is searched without its number, and the answer is compared
// with the player the number belongs to (following WBF_DEPRECATED and
// WBF_DELETED).
//
// The query gets its country from the team name (teamCountryCode),
// its year from the node, and women from the tournament or team name.
// Each distinct (number, name, country, year, women) is one entry,
// counted over its occurrences, and each distinct query is searched
// once.
//
// The report has the summary, then the entries by verdict, most
// frequent first: wrong, tied without the right one, none, tied with
// the right one and others, tied with the right one and only its
// namesakes (players with the same NAME).  Right ones are not
// listed.  Each line is
//
//   wbf | name | country year [W] | right player (grade) |
//     hits | times | first place
//
// - wbf: the number in the results, as the right player's number.
// - name: as in the results, which is the query.
// - country: the team's country code, or - if the team is not a
//   country; year: of the tournament; W: a women's event.
// - right player: the NAME of the right player in the WBF file, and
//   how compareNames grades it against the query.
// - hits: up to NameSearch::MAX_HITS, best first, each as
//   "wbf NAME [score country grade];" where score is the sum of
//   penalties (0 is perfect), country is the player's COUNTRY code and
//   grade is compareNames for that player.
// - times: occurrences of the entry; first place: the first node.

class SearchCheck
{
  private:

    // Among means within NameSearch::MARGIN of the best score.
    enum class Verdict : unsigned
    {
      RIGHT,                          // Unique, the right player
      TIED_NAMESAKE,                  // Ambiguous, only namesakes of the
                                      // right one, which is among
      TIED,                           // Ambiguous, the right one among
      WRONG,                          // Unique, another player
      TIED_WRONG,                     // Ambiguous, the right one not among
      NONE                            // Nothing found
    };

    static const size_t NUM_VERDICTS = 6;

    struct Entry
    {
      unsigned wbf = 0;               // The right player's number
      SearchQuery query;
      SearchResult result;
      Verdict verdict = Verdict::NONE;
      string truthName;               // As in the WBF file
      string truthGrade;              // compareNames with the right one
      unsigned count = 0;
      string where;                   // The first node with it
    };

    vector<Entry> entries;

    // wbf, name, country, year, women
    map<tuple<unsigned, string, string, unsigned, bool>, size_t> lookup;

    size_t numPairs[NUM_VERDICTS] = {};
    size_t numTimes[NUM_VERDICTS] = {};
    size_t numCandidates = 0;
    size_t numFuzzy = 0;
    size_t numGivenOnly = 0;

    // The entries, from the result names with a number in the WBF
    // file.
    void collect(
      const ResultsDB& resultsDB,
      const PlayerDB& playerDB,
      const TagCodes& countries);

    // The verdict on an entry's search result.
    static Verdict judge(
      const Entry& entry,
      const PlayerIndex& index);

    // The counts for the summary.
    void tally();

    void writeSection(
      ostream& out,
      const PlayerIndex& index,
      const string& heading,
      const Verdict verdict) const;


  public:

    void run(
      const ResultsDB& resultsDB,
      const PlayerDB& playerDB,
      const PlayerIndex& index,
      const TagCodes& countries);

    string summary() const;

    bool write(
      const string& fname,
      const PlayerIndex& index) const;
};
