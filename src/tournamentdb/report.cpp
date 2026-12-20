/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <iostream>

#include "report.h"
#include "../util/utils.h"


void reportError(
  const size_t lineNo,
  const string& msg,
  const string_view line)
{
  cerr << "Tournament file, line " << lineNo << ": " << msg;
  if (! line.empty())
    cerr << ": '" << line << "'";
  cerr << "\n";
}


bool isTournamentYear(const string_view s)
{
  unsigned y;
  if (s.size() == 5 && s[4] >= 'A' && s[4] <= 'Z')
    return parseYear(s.substr(0, 4), y);
  return s.size() == 4 && parseYear(s, y);
}
