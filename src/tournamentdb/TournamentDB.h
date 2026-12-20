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

#include "../util/Date.h"

using namespace std;

struct Options;


// A tag and its value as written, e.g. {"MOVEMENT", "Swiss"}.
using TagValue = pair<string, string>;


struct Stage
{
  string stage;                       // STAGE, empty if none
  string year;                        // YEAR, empty if none
  Date dateStart;                     // DATE_START (mandatory)
  Date dateEnd;                       // DATE_END (mandatory)
  vector<TagValue> fields;            // Other tags (MOVEMENT, WEEKEND)
  vector<string> bbonos;              // BBO numbers, each once, in order
};


struct Tournament
{
  string name;                        // TOURNAMENT_NAME, first key

  // Second key.  Usually YEAR, e.g. 2012.  A season over two years
  // without a YEAR in the header is 2012-13 (or 1999-2000), and so is a
  // tournament with no YEAR at all whose dates span New Year.  If several
  // tournaments have the same name and year, they become 2012A, 2012B
  // and so on in the order of DATE_START, DATE_END, AGE and GENDER.
  string year;

  Date dateStart;                     // Header DATE_START, else earliest
                                      // stage DATE_START
  Date dateEnd;                       // Header DATE_END, else latest
                                      // stage DATE_END
  Date stagesStart;                   // Tightest interval covering all
  Date stagesEnd;                     // stages, for overlap checks
  string age;                         // AGE, e.g. Open, Seniors, U26
  string gender;                      // GENDER, e.g. Open, Men, Women
  string city;                        // CITY, empty if none
  size_t lineNo = 0;                  // Where the tournament starts

  // The other header tags as written, e.g. SCORING, FORM, AGE, GENDER
  // (mandatory), MEET, COUNTRY, CITY.  A tag may repeat (CLUB).
  vector<TagValue> fields;

  vector<Stage> stages;
};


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
    mutable unordered_set<string> skipsSeen;

    bool readSkips(const string& fname);

    bool parseHeader(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      Tournament& tournament,
      string& headerYear) const;

    bool parseStage(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      Stage& stage,
      size_t& numBBO) const;

    bool parseTournament(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      Tournament& tournament,
      size_t& numBBO) const;

    bool setYear(
      Tournament& tournament,
      const string& headerYear) const;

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
