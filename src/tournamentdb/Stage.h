/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "TournamentYear.h"
#include "../util/DateRange.h"

using namespace std;

class BBOSkips;
class FileErrors;


// A tag and its value as written, e.g. {"MOVEMENT", "Swiss"}.
using TagValue = pair<string, string>;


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
    vector<string> bboNumbers;          // BBO numbers, each once, in order

  public:

    // Parses lines [begin, end) after a dash line.  Skipped BBO numbers
    // are left out.  numBBO counts every BBONO entry, skipped or not.
    bool parse(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      BBOSkips& skips,
      size_t& numBBO,
      FileErrors& errors);

    const string& name() const;
    const TournamentYear& year() const;
    const DateRange& dates() const;
    const vector<TagValue>& fields() const;
    const vector<string>& bbonos() const;
};
