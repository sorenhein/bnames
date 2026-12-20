/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

// The tournament file looks like this.
//
//   MEET World Team Championships        <- tournament header
//   TOURNAMENT_NAME Bermuda Bowl
//   ...
//   YEAR 1995                            <- optional here
//
//   ------------------------------       <- each stage starts so
//
//   YEAR 1995                            <- stage header
//   DATE_START 1995-10-08
//   DATE_END 1995-10-10
//   STAGE Final                          <- optional
//
//   INSTANCE 1                           <- optional sub-header
//
//   BBONO 7886                           <- a BBO file
//   DATE_ADDED 1995-10-08
//   BOARDS 1 16 | 333 lines
//   ...
//
//   ==============================       <- after each tournament
//
// After the last tournament comes a summary of names and counts,
// ending in "Number of matches <n>".


#include <iostream>
#include <algorithm>
#include <unordered_set>
#include <map>

#include "TournamentDB.h"
#include "report.h"

#include "../control/Options.h"
#include "../util/utils.h"


TournamentDB::TournamentDB()
{
  TournamentDB::reset();
}


void TournamentDB::reset()
{
  tournaments.clear();
  bbos.clear();
  numTournaments = 0;
  skips.clear();
  skipsSeen.clear();
}


size_t TournamentDB::size() const
{
  return numTournaments;
}


size_t TournamentDB::sizeBBO() const
{
  return bbos.size();
}


const Tournament * TournamentDB::find(
  const string& name,
  const string& year) const
{
  const auto it = tournaments.find(name);
  if (it == tournaments.end())
    return nullptr;

  const auto it2 = it->second.find(year);
  return (it2 == it->second.end() ? nullptr : &it2->second);
}


const BBOEntry * TournamentDB::findBBO(const string& bbono) const
{
  const auto it = bbos.find(bbono);
  return (it == bbos.end() ? nullptr : &it->second);
}


unsigned TournamentDB::assignLetters(vector<Tournament>& list) const
{
  // Tournaments with the same name and year get A, B, ... in the order
  // of Tournament::precedes, unless they clash.
  map<pair<string, TournamentYear>, vector<size_t>> groups;
  for (size_t i = 0; i < list.size(); i++)
    groups[{list[i].name(), list[i].year()}].push_back(i);

  unsigned numErrors = 0;

  for (auto& [key, group]: groups)
  {
    if (group.size() == 1)
      continue;

    if (group.size() > 26)
    {
      reportError(list[group[0]].lineNo(), "More than 26 tournaments " +
        list[group[0]].str());
      numErrors++;
      continue;
    }

    stable_sort(group.begin(), group.end(), [&list](size_t a, size_t b)
    {
      return list[a].precedes(list[b]);
    });

    for (size_t g = 0; g < group.size(); g++)
    {
      Tournament& t = list[group[g]];

      for (size_t h = 0; h < g; h++)
      {
        const Tournament& prev = list[group[h]];
        if (t.clashes(prev))
        {
          reportError(t.lineNo(), "Stages " + t.stagesDates().str() +
            " overlap " + prev.stagesDates().str() + " at line " +
            to_string(prev.lineNo()) + " with the same AGE " +
            t.age().str() + ", GENDER " + t.gender().str() +
            " and CITY '" + t.city() + "' (" + t.str() + ")");
          numErrors++;
        }
      }

      t.setLetter(static_cast<char>('A' + g));
    }
  }

  return numErrors;
}


unsigned TournamentDB::addBBOs(const Tournament& tournament)
{
  unsigned numErrors = 0;

  for (size_t s = 0; s < tournament.stages().size(); s++)
  {
    const Stage& stage = tournament.stages()[s];
    for (const auto& bbono: stage.bbonos())
    {
      const auto [it, inserted] =
        bbos.emplace(bbono, BBOEntry{&tournament, s, stage.name()});

      if (! inserted)
      {
        const Tournament * other = it->second.tournament;
        reportError(tournament.lineNo(), "BBONO " + bbono +
          " is also in " + other->str() +
          " (line " + to_string(other->lineNo()) + ")");
        numErrors++;
      }
    }
  }

  return numErrors;
}


bool TournamentDB::readSkips(const string& fname)
{
  string buffer;
  if (! readFile(fname, buffer))
  {
    cerr << "Cannot read skips file " << fname << "\n";
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  vector<string_view> words;
  bool ok = true;
  for (size_t i = 0; i < lines.size(); i++)
  {
    splitWords(lines[i], words);
    for (const auto& word: words)
    {
      if (! isDigits(word))
      {
        cerr << "Skips file, line " << i + 1 << ": Bad BBO number '" <<
          word << "'\n";
        ok = false;
      }
      else if (! skips.insert(string(word)).second)
      {
        cerr << "Skips file, line " << i + 1 << ": BBO number " <<
          word << " repeated\n";
        ok = false;
      }
    }
  }

  return ok;
}


bool TournamentDB::readResults(const Options& options)
{
  if (! options.fileResults.setFlag)
    return false;

  unsigned numErrors = 0;
  if (options.fileSkips.setFlag && ! TournamentDB::readSkips(
      options.fileSkips.name))
    numErrors++;

  string buffer;
  if (! readFile(options.fileResults.name, buffer))
  {
    cerr << "Cannot read tournament file " <<
      options.fileResults.name << "\n";
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  vector<Tournament> list;
  size_t numBBO = 0;
  unsigned numMatches = 0;
  bool haveSummary = false;

  // Tournaments end in a line of '='.
  size_t begin = 0;
  while (begin < lines.size())
  {
    size_t end = begin;
    while (end < lines.size() && ! isSeparator(lines[end], '='))
      end++;

    // The first non-empty line says whether this is a tournament
    // or the summary at the end.
    size_t first = begin;
    while (first < end && lines[first].empty())
      first++;

    if (first < end)
    {
      string_view tag, value;
      splitOnce(lines[first], ' ', tag, value);

      if (Tournament::isHeaderTag(tag))
      {
        Tournament tournament;
        if (! tournament.parse(lines, begin, end, skips, skipsSeen,
            numBBO))
          numErrors++;
        else if (tournament.hasBBOs())
          list.push_back(move(tournament));
        // Otherwise all its BBO numbers were skipped, so it is left out.
      }
      else
      {
        // The summary.  Only the total is checked.
        const string_view key = "Number of matches";
        for (size_t i = first; i < end; i++)
        {
          if (lines[i].substr(0, key.size()) == key &&
              parseUnsigned(trimmed(string(lines[i].substr(key.size()))),
                numMatches))
            haveSummary = true;
        }
        break;
      }
    }

    begin = end + 1;
  }

  numErrors += TournamentDB::assignLetters(list);

  for (auto& tournament: list)
  {
    auto& byYear = tournaments[tournament.name()];
    const string year = tournament.year().str();
    const auto [it, inserted] = byYear.emplace(year, move(tournament));
    if (! inserted)
    {
      reportError(it->second.lineNo(), "Tournament " +
        it->second.str() + " appears twice");
      numErrors++;
      continue;
    }

    numTournaments++;
    numErrors += TournamentDB::addBBOs(it->second);
  }

  if (haveSummary && numMatches != numBBO)
  {
    cerr << "Tournament file: summary says " << numMatches <<
      " matches, but there are " << numBBO << " BBONO entries\n";
    numErrors++;
  }

  vector<string> unused;
  for (const auto& bbono: skips)
    if (skipsSeen.count(bbono) == 0)
      unused.push_back(bbono);

  sort(unused.begin(), unused.end(), [](const string& a, const string& b)
  {
    return a.size() != b.size() ? a.size() < b.size() : a < b;
  });

  for (const auto& bbono: unused)
  {
    cerr << "Skips file: BBO number " << bbono <<
      " is not in the tournament file\n";
    numErrors++;
  }

  return numErrors == 0;
}
