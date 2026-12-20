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
#include "../util/DateRange.h"

using namespace std;

class BBOSkips;
class FileErrors;
class TagCodes;


// One stage of a tournament: a header with its dates, then BBO files,
// perhaps grouped by one-line sub-headers such as INSTANCE 1.

class Stage
{
  private:

    string stageName;                   // STAGE, empty if none
    TournamentYear stageYear;           // YEAR, empty if none
    DateRange range;                    // DATE_START to DATE_END
                                        // (both mandatory)
    vector<TagValue> tagValues;         // Other tags (MOVEMENT, WEEKEND)
    vector<BBOFile> bboFiles;           // BBO files, each number once,
                                        // in order, without skipped ones

  public:

    // Parses lines [begin, end) after a dash line.  Skipped BBO numbers
    // are left out.  numBBO counts every BBONO entry, skipped or not.
    // Team countries are looked up in countries.
    bool parse(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      const TagCodes& countries,
      BBOSkips& skips,
      size_t& numBBO,
      FileErrors& errors);

    const string& name() const;
    const TournamentYear& year() const;
    const DateRange& dates() const;
    const vector<TagValue>& fields() const;
    const vector<BBOFile>& files() const;
};
