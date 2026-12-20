/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "Team.h"
#include "Lookups.h"
#include "../util/Counter.h"
#include "../util/Date.h"
#include "../util/TagLines.h"

using namespace std;

class FileErrors;


// The sub-headers in force for a BBO file: the latest one-line
// paragraph of each kind before it in its stage, such as INSTANCE 1.
// Empty if none.

struct SubHeaders
{
  string instance;                      // INSTANCE
  string group;                         // GROUP
  string place;                         // PLACE
  string section;                       // SECTION
  string flight;                        // FLIGHT
};


// One BBO file of a stage: a paragraph such as
//
//   BBONO 7886
//   DATE_ADDED 1995-10-08
//   BOARDS 1 16 | 333 lines
//   SEGMENT 1 of 10
//   TEAM1_COUNTRY Canada
//
// BOARDS comes in three forms:
//
//   1 16 | 333 lines
//   1 10 NS | 71 lines                      (or EW)
//   header 1 10 | actual 2 10 | counts 9 0 0 | 87 lines

class BBOFile
{
  public:

    enum class Side : unsigned
    {
      BOTH, NS, EW
    };

  private:

    string bbono;                       // BBONO, all digits
    Date added;                         // DATE_ADDED

    unsigned headerFirst = 0;           // Boards as announced
    unsigned headerLast = 0;
    unsigned actualFirst = 0;           // Boards as found, the same as
    unsigned actualLast = 0;            // header unless "actual" is given
    Side boardSide = Side::BOTH;
    vector<unsigned> boardCounts;       // The "counts" numbers, if given
    unsigned numLines = 0;              // From "| 333 lines"

    // ROUND, SEGMENT and so on, each at most once.
    Counter roundNo;
    Counter segmentNo;
    Counter sessionNo;
    Counter matchNo;
    Counter halfNo;
    Counter tableNo;
    Counter setNo;
    Counter sectionNo;
    Counter quarterNo;
    Counter stanzaNo;

    // The counter tags and where they go.
    static const vector<pair<string_view, Counter BBOFile::*>> counterTags;

    SubHeaders subs;

    Team teams[2];                      // From TEAM1_ and TEAM2_ tags
    vector<TagValue> tagValues;         // The other tags (WEEKEND, DAY)

    bool parseBoards(const string_view value);

  public:

    // From the tag lines of the paragraph, which has the mandatory
    // BBONO, DATE_ADDED and BOARDS, and the sub-headers in force.
    // Team countries are looked up in lookups.
    bool parse(
      const vector<TagLine>& tagLines,
      const SubHeaders& subHeaders,
      const Lookups& lookups,
      FileErrors& errors);

    const string& number() const;
    const Date& dateAdded() const;

    unsigned firstBoard() const;        // Actual boards
    unsigned lastBoard() const;
    unsigned headerFirstBoard() const;  // Announced boards
    unsigned headerLastBoard() const;
    Side side() const;
    const vector<unsigned>& counts() const;
    unsigned lines() const;

    const Counter& round() const;
    const Counter& segment() const;
    const Counter& session() const;
    const Counter& match() const;
    const Counter& half() const;
    const Counter& table() const;
    const Counter& set() const;
    const Counter& section() const;
    const Counter& quarter() const;
    const Counter& stanza() const;

    const SubHeaders& subHeaders() const;

    const Team& team1() const;
    const Team& team2() const;

    const vector<TagValue>& fields() const;
};
