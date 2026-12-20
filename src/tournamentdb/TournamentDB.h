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

using namespace std;

struct Options;


struct BBOEntry
{
  const Tournament * tournament = nullptr;
  size_t stageNo = 0;                 // Index into tournament->stages
  string stage;                       // STAGE, empty if none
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

    // BBO numbers to ignore, and those of them actually seen.
    unordered_set<string> skips;
    unordered_set<string> skipsSeen;

    bool readSkips(const string& fname);

    unsigned assignLetters(vector<Tournament>& list) const;

    unsigned addBBOs(const Tournament& tournament);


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

    bool readResults(const Options& options);
};
