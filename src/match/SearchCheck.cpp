/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_map>

#include "SearchCheck.h"
#include "ResultContext.h"
#include "../playerdb/PlayerDB.h"
#include "../results/ResultsDB.h"
#include "../util/utils.h"


namespace
{
  const string VERDICT_NAMES[] =
  {
    "right", "tied with homonyms", "tied with others", "wrong",
    "tied without the right one", "none"
  };

  // The name without a trailing " (n)".
  string withoutHomonym(const string& name)
  {
    const size_t p = name.rfind(" (");
    if (p == string::npos || name.back() != ')')
      return name;
    for (size_t i = p + 2; i + 1 < name.size(); i++)
      if (name[i] < '0' || name[i] > '9')
        return name;
    return name.substr(0, p);
  }
}


void SearchCheck::run(
  const ResultsDB& resultsDB,
  const PlayerDB& playerDB,
  const PlayerIndex& index,
  const TagCodes& countries)
{
  entries.clear();
  lookup.clear();

  const NameSearch search(index);
  unordered_map<string, string> teamCountries;

  for (const auto& node: resultsDB.list())
  {
    const unsigned year = resultYear(node.year);

    for (const auto& rn: node.names)
    {
      unsigned ebl;
      if (rn.code != "EBL" || ! parseUnsigned(rn.number, ebl))
        continue;

      bool old;
      const Player * truth = playerDB.find(ebl, old);
      if (! truth)
        continue;

      auto tit = teamCountries.find(rn.team);
      if (tit == teamCountries.end())
        tit = teamCountries.emplace(rn.team,
          rn.team.empty() ? "" : teamCountryCode(rn.team, countries)).first;

      const bool women = isWomensEvent(node.tournament, rn.team);
      const auto key = make_tuple(truth->ebl(), rn.name, tit->second,
        year, women);

      auto it = lookup.find(key);
      if (it != lookup.end())
      {
        entries[it->second].count++;
        continue;
      }

      Entry entry;
      entry.ebl = truth->ebl();
      entry.query = {rn.name, tit->second, year, women};
      entry.count = 1;
      entry.where = node.header();
      entry.truthName = truth->name().str();
      entry.truthGrade = compareNames(truth->name(), rn.name).gradeStr();

      lookup.emplace(key, entries.size());
      entries.push_back(move(entry));
    }
  }

  // The searches, each distinct query once.
  map<tuple<string, string, unsigned, bool>, SearchResult> cache;
  for (auto& entry: entries)
  {
    const auto qkey = make_tuple(entry.query.name, entry.query.country,
      entry.query.year, entry.query.women);
    auto cit = cache.find(qkey);
    if (cit == cache.end())
      cit = cache.emplace(qkey, search.find(entry.query)).first;
    entry.result = cit->second;

    const auto& hits = entry.result.hits;
    auto isTruth = [&](const SearchHit& h)
    {
      return index.player(h.id).ebl() == entry.ebl;
    };

    switch (entry.result.outcome)
    {
      case SearchOutcome::NONE:
        entry.verdict = Verdict::NONE;
        break;
      case SearchOutcome::UNIQUE:
        entry.verdict = isTruth(hits[0]) ? Verdict::RIGHT : Verdict::WRONG;
        break;
      default:
      {
        // Homonyms are players with the same NAME but for the (n).
        const string base = withoutHomonym(entry.truthName);
        bool among = false, onlyHomonyms = true;
        for (const auto& h: hits)
        {
          if (h.score >= hits[0].score + NameSearch::MARGIN)
            break;
          if (isTruth(h))
            among = true;
          else if (withoutHomonym(index.player(h.id).name().str()) != base)
            onlyHomonyms = false;
        }
        entry.verdict = ! among ? Verdict::TIED_WRONG :
          onlyHomonyms ? Verdict::TIED_HOMONYM : Verdict::TIED;
      }
    }
  }

  fill(begin(numPairs), end(numPairs), 0);
  fill(begin(numTimes), end(numTimes), 0);
  numCandidates = numFuzzy = numGivenOnly = 0;
  for (const auto& entry: entries)
  {
    const size_t v = static_cast<size_t>(entry.verdict);
    numPairs[v]++;
    numTimes[v] += entry.count;
    numCandidates += entry.result.numCandidates;
    if (entry.result.fuzzySurname)
      numFuzzy++;
    if (entry.result.givenOnly)
      numGivenOnly++;
  }
}


string SearchCheck::summary() const
{
  ostringstream ss;
  for (size_t v = 0; v < NUM_VERDICTS; v++)
    ss << left << setw(28) << VERDICT_NAMES[v] <<
      right << setw(7) << numPairs[v] << " names " <<
      setw(7) << numTimes[v] << " times\n";
  ss << "Candidates graded " << numCandidates << " (" <<
    fixed << setprecision(1) <<
    (entries.empty() ? 0. :
      static_cast<double>(numCandidates) / entries.size()) <<
    " per name), " << numFuzzy << " names by surnames a few edits " <<
    "away, " << numGivenOnly << " by given names only\n";
  return ss.str();
}


void SearchCheck::writeSection(
  ostream& out,
  const PlayerIndex& index,
  const string& heading,
  const Verdict verdict) const
{
  vector<const Entry *> list;
  for (const auto& entry: entries)
    if (entry.verdict == verdict)
      list.push_back(&entry);

  sort(list.begin(), list.end(), [](const Entry * a, const Entry * b)
  {
    return a->count != b->count ? a->count > b->count : a->ebl < b->ebl;
  });

  out << "\n## " << heading << " (" << list.size() << ")\n";
  for (const Entry * e: list)
  {
    out << e->ebl << " | " << e->query.name << " | " <<
      (e->query.country.empty() ? "-" : e->query.country) << " " <<
      e->query.year << (e->query.women ? " W" : "") << " | " <<
      e->truthName << " (" << e->truthGrade << ") |";

    for (const auto& h: e->result.hits)
    {
      const Player& p = index.player(h.id);
      out << " " << p.ebl() << " " << p.name().str() << " [" <<
        h.score << " " << p.country() << " " << h.match.gradeStr() <<
        "];";
    }
    out << " | " << e->count << " | " << e->where << "\n";
  }
}


bool SearchCheck::write(
  const string& fname,
  const PlayerIndex& index) const
{
  ofstream out(fname);
  if (! out)
    return false;

  out << "# Result names with an EBL number, searched without it.\n";
  out << "# Made by names, and rewritten on each run.\n";
  out << "# Each line: EBL number | name in the results | " <<
    "country year (W for women) | right player (grade) | " <<
    "hits [score country grade] | times | first place\n";
  out << "\n" << SearchCheck::summary();

  writeSection(out, index, "Wrong", Verdict::WRONG);
  writeSection(out, index, "Tied without the right one",
    Verdict::TIED_WRONG);
  writeSection(out, index, "None", Verdict::NONE);
  writeSection(out, index, "Tied with the right one and others",
    Verdict::TIED);
  writeSection(out, index, "Tied with the right one and its homonyms",
    Verdict::TIED_HOMONYM);

  return static_cast<bool>(out);
}
