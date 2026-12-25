/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

#include "NameCheck.h"
#include "../playerdb/PlayerDB.h"
#include "../results/ResultsDB.h"
#include "../util/utils.h"
#include "../util/Report.h"


namespace
{
  const string ROW_NAMES[] =
  {
    "exact", "compatible", "fuzzy", "mismatch", "not in the WBF file"
  };
}


size_t NameCheck::row(const Entry& entry)
{
  return entry.found ? static_cast<size_t>(entry.match.grade) :
    NUM_ROWS - 1;
}


void NameCheck::run(
  const ResultsDB& resultsDB,
  const PlayerDB& playerDB)
{
  entries.clear();
  index.clear();

  for (const auto& node: resultsDB.list())
  {
    for (const auto& rn: node.names)
    {
      unsigned wbf;
      if (! rn.wbf(wbf))
        continue;

      const auto key = make_pair(wbf, rn.name);
      auto it = index.find(key);
      if (it != index.end())
      {
        entries[it->second].count++;
        continue;
      }

      Entry entry;
      entry.wbf = wbf;
      entry.name = rn.name;
      entry.count = 1;
      entry.where = node.header();

      const Player * player = playerDB.find(wbf, entry.old);
      if (player)
      {
        entry.found = true;
        entry.wbfName = player->name().str();
        entry.match = compareNames(player->name(), rn.name);
        if (entry.old)
          entry.match.notes.insert(entry.match.notes.begin(),
            "replaced by WBF " + to_string(player->wbf()));
      }

      index.emplace(key, entries.size());
      entries.push_back(move(entry));
    }
  }

  fill(begin(numPairs), end(numPairs), 0);
  fill(begin(numTimes), end(numTimes), 0);
  for (const auto& entry: entries)
  {
    const size_t r = NameCheck::row(entry);
    numPairs[r]++;
    numTimes[r] += entry.count;
  }
}


string NameCheck::summary() const
{
  ostringstream ss;
  for (size_t r = 0; r < NUM_ROWS; r++)
    ss << left << setw(20) << ROW_NAMES[r] <<
      right << setw(7) << numPairs[r] << " names " <<
      setw(7) << numTimes[r] << " times\n";
  return ss.str();
}


void NameCheck::writeSection(
  ostream& out,
  const string& heading,
  const size_t r,
  const bool distanceOnly) const
{
  vector<const Entry *> list;
  for (const auto& entry: entries)
    if (NameCheck::row(entry) == r &&
        (! distanceOnly || entry.match.distance > 0 ||
          entry.match.initials > 0))
      list.push_back(&entry);

  sort(list.begin(), list.end(), [](const Entry * a, const Entry * b)
  {
    return a->wbf != b->wbf ? a->wbf < b->wbf : a->name < b->name;
  });

  writeReportSection(out, heading, list.size());
  for (const Entry * e: list)
  {
    out << e->wbf << " | " << e->name << " | " << e->wbfName << " | " <<
      e->match.notesStr() << " | " << e->match.distance << " | " <<
      e->match.initials << " | " <<
      e->count << " | " << e->where << "\n";
  }
}


bool NameCheck::write(const string& fname) const
{
  ofstream out(fname);
  if (! out)
    return false;

  writeReportHead(out, "Names in the scraped results with a WBF "
    "number, checked against the WBF file.",
    "Each line: WBF number | name in the results | name in the WBF "
    "file | how they differ | distance | initials | times | first place");
  out << "\n" << NameCheck::summary();

  writeSection(out, "Not in the WBF file", NUM_ROWS - 1);
  writeSection(out, "Mismatch", static_cast<size_t>(MatchGrade::MISMATCH));
  writeSection(out, "Fuzzy", static_cast<size_t>(MatchGrade::FUZZY));
  writeSection(out, "Compatible",
    static_cast<size_t>(MatchGrade::COMPATIBLE));
  writeSection(out, "Exact but with a distance or initials",
    static_cast<size_t>(MatchGrade::EXACT), true);

  return static_cast<bool>(out);
}
