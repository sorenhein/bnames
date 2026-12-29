/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <map>
#include <string>
#include <vector>

#include "NameSearch.h"

using namespace std;

class TagCodes;
class PlayerDB;


// The WBF rankings (open, mixed, senior and women), each a |-separated
// file made by parse_wbf_rankings.py in DIR_RANKINGS, matched to the
// WBF file by NameSearch.  The query is the ranking's name with the
// code of its country, and women for the women's list.
//
// Each ranking file is rewritten with the WBF number as its first
// field, or ? if no player fits, several fit equally, or the only one
// that fits scores worse than MAX_SCORE:
//
//   WBF|Rank|Title|Name|Country|MP|PP
//
// A file that already has the WBF field (edited by hand) is not
// rewritten but checked: each row's WBF number must be there, belong to
// a player in the WBF file (not by WBF_DEPRECATED or WBF_DELETED), and
// be the unique best hit of the search, within MAX_SCORE.  The check
// report lists the rows that fail, a section per reason.
//
// The report lists the ? rows and the found rows to check, a section
// per issue, each by list and rank:
//
// - not found: no player fits the name;
// - tied: several fit equally well (the WBF file may need a
//   country or a gender to tell them apart);
// - weak: only one fits, but too poorly to take;
// - a row that the ranking repeats exactly;
// - the same player for several different rows of one list;
// - the player's COUNTRY and COUNTRY_DEPRECATED do not include the
//   ranking's country;
// - a man in the women's list;
// - the name fits, but not exactly.
//
// A found row can be in several of the last five sections.

class RankingMatch
{
  private:

    // The issues of a found row, as bits.
    enum Issue : unsigned
    {
      ISSUE_REPEAT = 0x1,
      ISSUE_SAME_PLAYER = 0x2,
      ISSUE_COUNTRY = 0x4,
      ISSUE_MAN = 0x8,
      ISSUE_NAME = 0x10
    };

    static const size_t NUM_ISSUES = 5;

    // A checked row's WBF number against the search.
    enum class Check : unsigned
    {
      OK,
      MISSING,                        // Not a number (?, empty)
      UNKNOWN,                        // Not in the WBF file
      DEPRECATED,                     // A WBF_DEPRECATED or WBF_DELETED no.
      NONE,                           // The search finds nobody
      OTHER,                          // A unique best that is another
      TIED_WITH,                      // Tied, the number among the best
      TIED_WITHOUT,                   // Tied, the number not among them
      WEAK                            // The number, but above MAX_SCORE
    };

    static const size_t NUM_CHECKS = 9;

    struct Row
    {
      size_t lineNo = 0;
      vector<string> fields;          // Rank Title Name Country MP PP
      string code;                    // Of the country, or "" if unknown
      SearchResult result;
      unsigned wbf = 0;               // 0 for ?
      unsigned issues = 0;
      vector<unsigned> sameAs;        // Ranks of different rows with
                                      // the same wbf

      // When checking: the WBF field as written, its player (current
      // number) and how the name fits it.
      string given;
      unsigned givenWBF = 0;
      string givenName;
      string givenGrade;
      Check check = Check::OK;
    };

    struct List
    {
      string name;                    // open, mixed, senior, women
      string file;
      vector<Row> rows;
      size_t numFound = 0;
      size_t numTied = 0;
      size_t numNone = 0;
      size_t numWeak = 0;
      size_t numIssue[NUM_ISSUES] = {};  // By issue bit
      bool checking = false;          // Had the WBF field
      size_t numCheck[NUM_CHECKS] = {};
    };

    vector<List> lists;

    // Ranking countries that are not in countries.txt, with counts.
    map<string, size_t> unknownCountries;

    // The ? rows by country code (or the ranking's name if unknown).
    map<string, size_t> missingByCountry;

    bool readList(
      List& list,
      const TagCodes& countries);

    // The checks of the rows of a list with the WBF field.
    static void checkGiven(
      List& list,
      const PlayerDB& playerDB,
      const PlayerIndex& index);

    // Also sets the given player of the row.
    static Check judgeGiven(
      Row& row,
      const PlayerDB& playerDB,
      const PlayerIndex& index);

    void writeCheckRow(
      ostream& out,
      const List& list,
      const Row& row,
      const PlayerIndex& index) const;

    void matchList(
      List& list,
      const PlayerIndex& index);

    // Sets the issues of the found rows.
    static void checkList(
      List& list,
      const PlayerIndex& index);

    static bool writeList(const List& list);

    // A row's line in the report.
    void writeRow(
      ostream& out,
      const List& list,
      const Row& row,
      const PlayerIndex& index) const;

    // The rows of all lists that pass the test, in list and rank order.
    template<class Test>
    void writeSection(
      ostream& out,
      const PlayerIndex& index,
      const string& heading,
      Test test) const;


  public:

    // A unique hit that scores worse than this is not taken.
    static const unsigned MAX_SCORE = 9;

    // The four lists in dir.  False if any is missing or bad (and
    // reported); the others are still matched.
    bool run(
      const string& dir,
      const TagCodes& countries,
      const PlayerDB& playerDB,
      const PlayerIndex& index);

    // Whether any list was matched, or checked.
    bool matching() const;
    bool checking() const;

    // Counts, one line each.
    string summary() const;
    string checkSummary() const;

    // The report, and each matched ranking file with its WBF field.
    // Checked files are not written.
    bool write(
      const string& fname,
      const PlayerIndex& index) const;

    // The rows of the checked lists that fail.
    bool writeCheck(
      const string& fname,
      const PlayerIndex& index) const;
};
