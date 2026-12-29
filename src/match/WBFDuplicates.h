/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <vector>

using namespace std;

class PlayerDB;
class Player;


// WBF players who share an NBO number (NBO or NBO_DEPRECATED, not a
// placeholder, any country) or exactly the same name.  Either may be
// one person with two WBF numbers.  With a file of new players (-E),
// only the groups with a new player are kept, so that a merge does
// not bring in a player twice.

class WBFDuplicates
{
  private:

    struct Group
    {
      string key;                     // "NBO NLD 1234" or the name
      vector<const Player *> players; // In WBF order
    };

    vector<Group> byNBO;
    vector<Group> byName;

    const PlayerDB * wbfDB = nullptr;

    void writeGroups(
      ofstream& out,
      const string& title,
      const vector<Group>& groups) const;


  public:

    void run(const PlayerDB& playerDB);

    // Counts, one line.
    string summary() const;

    bool write(const string& fname) const;
};
