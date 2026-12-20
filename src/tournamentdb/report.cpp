/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <iostream>

#include "report.h"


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

