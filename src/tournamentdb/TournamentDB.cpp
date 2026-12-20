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

#include "../control/Options.h"
#include "../util/FileErrors.h"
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
  skips.reset();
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


void TournamentDB::assignLetters(
  vector<Tournament>& list,
  FileErrors& errors) const
{
  // Tournaments with the same name and year get A, B, ... in the order
  // of Tournament::precedes, unless they clash.
  map<pair<string, TournamentYear>, vector<size_t>> groups;
  for (size_t i = 0; i < list.size(); i++)
    groups[{list[i].name(), list[i].year()}].push_back(i);

  for (auto& [key, group]: groups)
  {
    if (group.size() == 1)
      continue;

    if (group.size() > 26)
    {
      errors.report(list[group[0]].lineNo(), "More than 26 tournaments " +
        list[group[0]].str());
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
          errors.report(t.lineNo(), "Stages " + t.stagesDates().str() +
            " overlap " + prev.stagesDates().str() + " at line " +
            to_string(prev.lineNo()) + " with the same AGE " +
            t.age().str() + ", GENDER " + t.gender().str() +
            " and CITY '" + t.city() + "' (" + t.str() + ")");
        }
      }

      t.setLetter(static_cast<char>('A' + g));
    }
  }
}


void TournamentDB::addBBOs(
  const Tournament& tournament,
  FileErrors& errors)
{
  for (size_t s = 0; s < tournament.stages().size(); s++)
  {
    const Stage& stage = tournament.stages()[s];
    for (const auto& file: stage.files())
    {
      const string& bbono = file.number();
      const auto [it, inserted] =
        bbos.emplace(bbono, BBOEntry{&tournament, s, stage.name(), &file});

      if (! inserted)
      {
        const Tournament * other = it->second.tournament;
        errors.report(tournament.lineNo(), "BBONO " + bbono +
          " is also in " + other->str() +
          " (line " + to_string(other->lineNo()) + ")");
      }
    }
  }
}


bool TournamentDB::readResults(
  const Options& options,
  const TagCodes& countries)
{
  if (! options.fileResults.setFlag)
    return false;

  FileErrors skipErrors("Skips file");
  if (options.fileSkips.setFlag)
    skips.read(options.fileSkips.name, skipErrors);

  FileErrors errors("Tournament file");

  string buffer;
  if (! readFile(options.fileResults.name, buffer))
  {
    errors.report("Cannot read " + options.fileResults.name);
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
        // Left out if it has errors (they are reported) or if all its
        // BBO numbers were skipped.
        if (tournament.parse(lines, begin, end, countries, skips, numBBO,
              errors) &&
            tournament.hasBBOs())
          list.push_back(move(tournament));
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

  TournamentDB::assignLetters(list, errors);

  for (auto& tournament: list)
  {
    auto& byYear = tournaments[tournament.name()];
    const string year = tournament.year().str();
    const auto [it, inserted] = byYear.emplace(year, move(tournament));
    if (! inserted)
    {
      errors.report(it->second.lineNo(), "Tournament " +
        it->second.str() + " appears twice");
      continue;
    }

    numTournaments++;
    TournamentDB::addBBOs(it->second, errors);
  }

  if (haveSummary && numMatches != numBBO)
    errors.report("Summary says " + to_string(numMatches) +
      " matches, but there are " + to_string(numBBO) + " BBONO entries");

  skips.reportUnseen(skipErrors);

  return errors.count() == 0 && skipErrors.count() == 0;
}
