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
#include "../util/Report.h"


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


void SearchCheck::collect(
  const ResultsDB& resultsDB,
  const PlayerDB& playerDB,
  const TagCodes& countries)
{
  const TeamCountries teamCountries(countries);

  for (const auto& node: resultsDB.list())
  {
    const unsigned year = resultYear(node.year);

    for (const auto& rn: node.names)
    {
      unsigned ebl;
      if (! rn.ebl(ebl))
        continue;

      bool old;
      const Player * truth = playerDB.find(ebl, old);
      if (! truth)
        continue;

      const string& country = teamCountries.code(rn.team);
      const bool women = isWomensEvent(node.tournament, rn.team);
      const auto key = make_tuple(truth->ebl(), rn.name, country, year,
        women);

      auto it = lookup.find(key);
      if (it != lookup.end())
      {
        entries[it->second].count++;
        continue;
      }

      Entry entry;
      entry.ebl = truth->ebl();
      entry.query = {rn.name, country, year, women};
      entry.count = 1;
      entry.where = node.header();
      entry.truthName = truth->name().str();
      entry.truthGrade = compareNames(truth->name(), rn.name).gradeStr();

      lookup.emplace(key, entries.size());
      entries.push_back(move(entry));
    }
  }
}


SearchCheck::Verdict SearchCheck::judge(
  const Entry& entry,
  const PlayerIndex& index)
{
  const auto& hits = entry.result.hits;
  auto isTruth = [&](const SearchHit& h)
  {
    return index.player(h.id).ebl() == entry.ebl;
  };

  switch (entry.result.outcome)
  {
    case SearchOutcome::NONE:
      return Verdict::NONE;
    case SearchOutcome::UNIQUE:
      return isTruth(hits[0]) ? Verdict::RIGHT : Verdict::WRONG;
    default:
      break;
  }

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
  return ! among ? Verdict::TIED_WRONG :
    onlyHomonyms ? Verdict::TIED_HOMONYM : Verdict::TIED;
}


void SearchCheck::tally()
{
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


void SearchCheck::run(
  const ResultsDB& resultsDB,
  const PlayerDB& playerDB,
  const PlayerIndex& index,
  const TagCodes& countries)
{
  entries.clear();
  lookup.clear();
  SearchCheck::collect(resultsDB, playerDB, countries);

  // The searches, each distinct query once.
  const NameSearch search(index);
  map<tuple<string, string, unsigned, bool>, SearchResult> cache;
  for (auto& entry: entries)
  {
    const auto qkey = make_tuple(entry.query.name, entry.query.country,
      entry.query.year, entry.query.women);
    auto cit = cache.find(qkey);
    if (cit == cache.end())
      cit = cache.emplace(qkey, search.find(entry.query)).first;
    entry.result = cit->second;
    entry.verdict = SearchCheck::judge(entry, index);
  }

  SearchCheck::tally();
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

  writeReportSection(out, heading, list.size());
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

  writeReportHead(out, "Result names with an EBL number, searched "
    "without it.",
    "Each line: EBL number | name in the results | country year (W for "
    "women) | right player (grade) | hits [score country grade] | "
    "times | first place");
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
