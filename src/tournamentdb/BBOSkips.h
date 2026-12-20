/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <unordered_set>

using namespace std;

class FileErrors;


// BBO numbers to ignore in the tournament file (FILE_SKIPS), and which
// of them were actually seen there.

class BBOSkips
{
  private:

    unordered_set<string> skips;
    unordered_set<string> seen;

  public:

    void reset();

    // BBO numbers separated by white space.
    bool read(
      const string& fname,
      FileErrors& errors);

    // True if bbono is to be skipped, and then it counts as seen.
    bool skip(const string& bbono);

    // Reports, in numerical order, the skips that were never seen.
    void reportUnseen(FileErrors& errors) const;
};
