/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <map>
#include <string>
#include <vector>

#include "NameMatch.h"

using namespace std;

class ResultsDB;
class PlayerDB;


// Checks the names in the scraped results that come with an EBL number
// against that player in the EBL file.  Each distinct pair of number
// and name is checked once and counted.

class NameCheck
{
  private:

    struct Entry
    {
      unsigned ebl = 0;
      string name;                    // As in the results
      string eblName;                 // As in the EBL file, if found
      bool found = false;             // The number is in the EBL file
      bool old = false;               // Only as a replaced number
      NameMatch match;
      unsigned count = 0;
      string where;                   // The first node with it
    };

    vector<Entry> entries;
    map<pair<unsigned, string>, size_t> index;

    // Distinct pairs and all occurrences, by grade, with not found last.
    static const size_t NUM_ROWS = 5;
    size_t numPairs[NUM_ROWS] = {};
    size_t numTimes[NUM_ROWS] = {};

    static size_t row(const Entry& entry);

    void writeSection(
      ostream& out,
      const string& heading,
      const size_t r,
      const bool distanceOnly = false) const;


  public:

    void run(
      const ResultsDB& resultsDB,
      const PlayerDB& playerDB);

    // The counts by grade, one line each.
    string summary() const;

    // The summary, then everything but the exact matches, by grade.
    bool write(const string& fname) const;
};
