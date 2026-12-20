/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;


// Shared by the parsers of the tournament file.

// "Tournament file, line <lineNo>: <msg>: '<line>'".
void reportError(
  const size_t lineNo,
  const string& msg,
  const string_view line = string_view());
