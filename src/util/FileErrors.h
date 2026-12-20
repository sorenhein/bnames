/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;


// Reports errors in an input file and counts them.  Messages look like
//   Tournament file, line 12: Bad date: 'DATE_END 1995-13-10'

class FileErrors
{
  private:

    string label;                       // E.g. "Tournament file"
    unsigned numErrors = 0;

  public:

    explicit FileErrors(const string& fileLabel);

    // With a line number, and the line itself if not empty.
    void report(
      const size_t lineNo,
      const string& msg,
      const string_view line = string_view());

    // About the file as a whole.
    void report(const string& msg);

    unsigned count() const;
};
