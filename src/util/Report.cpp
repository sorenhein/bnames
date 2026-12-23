/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "Report.h"


void writeReportHead(
  ostream& out,
  const string& what,
  const string& each)
{
  out << "# " << what << "\n";
  out << "# Made by names, and rewritten on each run.\n";
  out << "# " << each << "\n";
}


void writeReportSection(
  ostream& out,
  const string& heading)
{
  out << "\n## " << heading << "\n";
}


void writeReportSection(
  ostream& out,
  const string& heading,
  const size_t count)
{
  writeReportSection(out, heading + " (" + to_string(count) + ")");
}
