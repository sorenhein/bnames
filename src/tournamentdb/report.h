/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;


// Helpers shared by the parsers of the tournament file.

// "Tournament file, line <lineNo>: <msg>: '<line>'".
void reportError(
  const size_t lineNo,
  const string& msg,
  const string_view line = string_view());

// 1995, or 2012F if a letter is already given.
bool isTournamentYear(const string_view s);
