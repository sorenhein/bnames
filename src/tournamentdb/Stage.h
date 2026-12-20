/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "BBOFile.h"
#include "TournamentYear.h"
#include "Choices.h"
#include "Lookups.h"
#include "../util/DateRange.h"

using namespace std;

class BBOSkips;
class FileErrors;


// One stage of a tournament: a header with its dates, then BBO files,
// perhaps grouped by one-line sub-headers such as INSTANCE 1.

class Stage
{
  private:

    string stageName;                   // STAGE, empty if none
    TournamentYear stageYear;           // YEAR, empty if none
    DateRange range;                    // DATE_START to DATE_END
                                        // (both mandatory)
    Movement stageMovement;             // MOVEMENT, empty if none
    vector<TagValue> tagValues;         // Other tags (WEEKEND)
    vector<BBOFile> bboFiles;           // BBO files, each number once,
                                        // in order, without skipped ones

    // The first paragraph, with the stage's own tags.
    void parseHeader(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      FileErrors& errors);

    // A one-line paragraph such as INSTANCE 1, which updates subs.
    static void parseSubHeader(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      const string_view tag,
      const string_view value,
      SubHeaders& subs,
      FileErrors& errors);

    // A BBONO paragraph that is not skipped.  Added to bboFiles unless
    // it has errors or its number is already in the stage.
    void parseBBO(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      const SubHeaders& subs,
      const Lookups& lookups,
      FileErrors& errors);

  public:

    // Parses lines [begin, end) after a dash line.  Skipped BBO numbers
    // are left out.  numBBO counts every BBONO entry, skipped or not.
    // Team countries are looked up in lookups.
    bool parse(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      const Lookups& lookups,
      BBOSkips& skips,
      size_t& numBBO,
      FileErrors& errors);

    const string& name() const;
    const TournamentYear& year() const;
    const DateRange& dates() const;
    const Movement& movement() const;
    const vector<TagValue>& fields() const;
    const vector<BBOFile>& files() const;
};
