/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <iostream>
#include <vector>
#include <algorithm>

#include "BBOSkips.h"
#include "../util/FileErrors.h"
#include "../util/utils.h"


void BBOSkips::reset()
{
  skips.clear();
  seen.clear();
}


bool BBOSkips::read(
  const string& fname,
  FileErrors& errors)
{
  string buffer;
  if (! readFile(fname, buffer))
  {
    errors.report("Cannot read " + fname);
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  const unsigned before = errors.count();
  vector<string_view> words;

  for (size_t i = 0; i < lines.size(); i++)
  {
    splitWords(lines[i], words);
    for (const auto& word: words)
    {
      if (! isDigits(word))
        errors.report(i + 1, "Bad BBO number '" + string(word) + "'");
      else if (! skips.insert(string(word)).second)
        errors.report(i + 1, "BBO number " + string(word) + " repeated");
    }
  }

  return errors.count() == before;
}


bool BBOSkips::skip(const string& bbono)
{
  if (skips.count(bbono) == 0)
    return false;

  seen.insert(bbono);
  return true;
}


void BBOSkips::reportUnseen(FileErrors& errors) const
{
  vector<string> unseen;
  for (const auto& bbono: skips)
    if (seen.count(bbono) == 0)
      unseen.push_back(bbono);

  sort(unseen.begin(), unseen.end(), [](const string& a, const string& b)
  {
    return a.size() != b.size() ? a.size() < b.size() : a < b;
  });

  for (const auto& bbono: unseen)
    errors.report("BBO number " + bbono + " is not in the tournament file");
}
