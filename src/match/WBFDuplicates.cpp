/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/


#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>

#include "WBFDuplicates.h"
#include "../playerdb/PlayerDB.h"


namespace
{
  // The groups of two or more players, in key order, each in WBF
  // order; with new players, only groups with one of them.
  template <typename T>
  void collect(
    const map<string, vector<const Player *>>& all,
    const PlayerDB& playerDB,
    T& groups)
  {
    groups.clear();
    for (const auto& [key, players]: all)
    {
      if (players.size() < 2)
        continue;

      bool anyNew = ! playerDB.hasNew();
      for (const Player * p: players)
        if (playerDB.isNew(p->wbf()))
          anyNew = true;
      if (! anyNew)
        continue;

      groups.push_back({key, players});
      sort(groups.back().players.begin(), groups.back().players.end(),
        [](const Player * a, const Player * b)
      {
        return a->wbf() < b->wbf();
      });
    }
  }
}


void WBFDuplicates::run(const PlayerDB& playerDB)
{
  wbfDB = &playerDB;

  map<string, vector<const Player *>> nbos, names;
  for (const auto& [wbf, player]: playerDB.list())
  {
    vector<string> keys;
    for (const auto& w: player.nboAll())
      if (! w.empty())
        keys.push_back("NBO " + w.str());
    if (! player.nboOld().empty())
      keys.push_back("NBO " + player.nboOld().str());

    // A player with the same number twice counts once.
    sort(keys.begin(), keys.end());
    keys.erase(unique(keys.begin(), keys.end()), keys.end());
    for (const auto& k: keys)
      nbos[k].push_back(&player);

    names[player.name().str()].push_back(&player);
  }

  collect(nbos, playerDB, byNBO);
  collect(names, playerDB, byName);
}


string WBFDuplicates::summary() const
{
  ostringstream ss;
  ss << "  " << byNBO.size() << " NBO numbers and " << byName.size() <<
    " names shared by several WBF players" <<
    (wbfDB && wbfDB->hasNew() ? ", at least one of them new" : "") <<
    "\n";
  return ss.str();
}


void WBFDuplicates::writeGroups(
  ofstream& out,
  const string& title,
  const vector<Group>& groups) const
{
  out << "\n## " << title << " (" << groups.size() << ")\n";
  for (const auto& g: groups)
  {
    out << g.key << "\n";
    for (const Player * p: g.players)
    {
      out << "  WBF " << p->wbf() << " | " << p->name().str() << " | " <<
        p->country() << " | " << p->gender().str();
      for (const auto& w: p->nboAll())
        if (! w.empty())
          out << " | NBO " << w.str();
      if (! p->nboOld().empty())
        out << " | NBO_DEPRECATED " << p->nboOld().str();
      if (wbfDB->isNew(p->wbf()))
        out << " | new";
      out << "\n";
    }
  }
}


bool WBFDuplicates::write(const string& fname) const
{
  ofstream out(fname);
  if (! out)
    return false;

  out << "# WBF players who share an NBO number or a name\n";
  out << "# Made by names, and rewritten on each run.\n";
  out << "# key, then WBF number | NAME | COUNTRY | GENDER | NBO numbers\n";
  out << "#\n";
  out << "# The NBO numbers are NBO and NBO_DEPRECATED, not placeholders.\n";
  out << "# The names are the same as written.  Either may be one person\n";
  out << "# with two WBF numbers.";
  if (wbfDB->hasNew())
    out << "  With a file of new players, only the\n" <<
      "# groups with a new player (marked new) are listed.";
  out << "\n\n" << WBFDuplicates::summary();

  WBFDuplicates::writeGroups(out, "Shared NBO numbers", byNBO);
  WBFDuplicates::writeGroups(out, "Shared names", byName);
  return true;
}
