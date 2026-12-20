/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <unordered_set>

#include "Tournament.h"
#include "BBOSkips.h"

using namespace std;

struct Options;
class FileErrors;


// Where a BBO file was played.  The pointers are into the
// tournaments, which do not change once read.

struct BBOEntry
{
  const Tournament * tournament = nullptr;
  size_t stageNo = 0;                 // Index into tournament->stages()
  string stage;                       // STAGE, empty if none
  const BBOFile * file = nullptr;     // DATE_ADDED, BOARDS etc.
};


class TournamentDB
{
  private:

    // TOURNAMENT_NAME -> year -> tournament.  Pointers to tournaments
    // stay valid as the maps grow.
    unordered_map<string, unordered_map<string, Tournament>> tournaments;

    // BBO number -> where it was played.
    unordered_map<string, BBOEntry> bbos;

    size_t numTournaments;

    BBOSkips skips;

    // Splits lines at the lines of '=' and parses each tournament.
    // Tournaments with errors, or with only skipped BBO numbers, are
    // left out.
    void parseTournaments(
      const vector<string_view>& lines,
      const Lookups& lookups,
      vector<Tournament>& list,
      FileErrors& errors);

    void assignLetters(
      vector<Tournament>& list,
      FileErrors& errors) const;

    void addBBOs(
      const Tournament& tournament,
      FileErrors& errors);


  public:

    TournamentDB();

    // The BBO entries point into the tournaments.
    TournamentDB(const TournamentDB&) = delete;
    TournamentDB& operator = (const TournamentDB&) = delete;

    void reset();

    size_t size() const;

    size_t sizeBBO() const;

    // Return nullptr if not found.
    const Tournament * find(
      const string& name,
      const string& year) const;

    const BBOEntry * findBBO(const string& bbono) const;

    // Tournament and team countries and organizations are checked
    // against lookups.
    bool readResults(
      const Options& options,
      const Lookups& lookups);
};
