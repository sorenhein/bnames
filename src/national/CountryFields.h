/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <map>
#include <string>
#include <vector>

#include "../util/FileErrors.h"

using namespace std;


// The fields.txt of a country directory, which says what the columns
// of its files are.  One section per file, separated by empty lines:
//
//   players.txt:
//   ID
//   Last
//   First
//   clubs clubs.txt
//   MPcurrent 2025
//
//   clubs.txt:
//   ID_club
//   name
//
// A field may name the file its values refer to (clubs are keys of
// clubs.txt) and the year of a snapshot (masterpoints as of 2025).
// A field followed by the word ignore is a column that is skipped
// (e.g. "matchpoint_average ignore"); its name need not be known.

struct FieldSpec
{
  string name;                  // E.g. MPcurrent
  string file;                  // E.g. clubs.txt, or empty
  unsigned year = 0;            // E.g. 2025, or 0
  bool ignore = false;          // The column is skipped
  size_t lineNo = 0;            // In fields.txt
};


class CountryFields
{
  private:

    map<string, vector<FieldSpec>> sections;


  public:

    // False if the file cannot be read or has errors, which are
    // reported.
    bool read(
      const string& fname,
      FileErrors& errors);

    // The fields of a file, or nullptr if it has no section.
    const vector<FieldSpec> * fields(const string& file) const;
};
