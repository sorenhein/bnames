/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "YearDates.h"
#include "TournamentYear.h"
#include "../util/DateRange.h"
#include "../util/FileErrors.h"
#include "../util/TagLines.h"


bool readYearOrDate(
  const TagLine& tl,
  TournamentYear& year,
  DateRange& range,
  FileErrors& errors)
{
  if (tl.tag == "YEAR")
    setOrReport(year, tl, errors, "Bad year");
  else if (tl.tag == "DATE_START")
  {
    if (! range.setStart(tl.value))
      errors.report(tl.lineNo, "Bad date", tl.text);
  }
  else if (tl.tag == "DATE_END")
  {
    if (! range.setEnd(tl.value))
      errors.report(tl.lineNo, "Bad date", tl.text);
  }
  else
    return false;

  return true;
}
