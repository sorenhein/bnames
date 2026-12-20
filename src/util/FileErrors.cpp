/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <iostream>

#include "FileErrors.h"


FileErrors::FileErrors(const string& fileLabel)
{
  label = fileLabel;
}


void FileErrors::report(
  const size_t lineNo,
  const string& msg,
  const string_view line)
{
  cerr << label << ", line " << lineNo << ": " << msg;
  if (! line.empty())
    cerr << ": '" << line << "'";
  cerr << "\n";
  numErrors++;
}


void FileErrors::report(const string& msg)
{
  cerr << label << ": " << msg << "\n";
  numErrors++;
}


unsigned FileErrors::count() const
{
  return numErrors;
}
