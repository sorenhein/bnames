/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

using namespace std;

struct TagLine;
class TournamentYear;
class DateRange;
class FileErrors;


// Handles YEAR, DATE_START and DATE_END, which tournament and stage
// headers share, reporting a bad value.  False for any other tag,
// which is left to the caller.

bool readYearOrDate(
  const TagLine& tl,
  TournamentYear& year,
  DateRange& range,
  FileErrors& errors);
