/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <map>
#include <unordered_map>
#include <utility>
#include <string>
#include <vector>

using namespace std;

class ResultsDB;
class PlayerDB;
class TagCodes;
class PlayerName;
class TeamCountries;


// The EBL numbers in the scraped results that are not in the EBL file,
// written as blocks for it: NAME, COUNTRY, EBL and GENDER.
//
// NAME is turned from "SURNAME Given" into "Given SURNAME".  COUNTRY is
// the country of the player's team if the team name is (or starts
// with) a country, otherwise the team name as written, to be looked
// at by hand, or ? without a team.  GENDER is F after a women's event,
// otherwise from how the first given name is split in the EBL file,
// or ? if that is not clear.
//
// The teams that are not countries are also listed with all of their
// players, and the countries of those that are in the EBL file.

class NewPlayers
{
  private:

    struct Candidate
    {
      unsigned ebl = 0;
      map<string, unsigned> names;    // As in the results, with counts
      map<string, unsigned> teams;    // Non-empty, with counts
      bool women = false;             // Played in a women's event

      string name;                    // Given SURNAME
      string country;                 // Display name, team or ?
      string gender;                  // M, F or ?
      bool nameOK = true;             // Parses as an EBL name
    };

    struct TeamMember
    {
      unsigned ebl = 0;
      string name;                    // As in the results
      string country;                 // Display name, or "" if new
    };

    struct TeamInfo
    {
      map<string, unsigned> places;   // Node headers, with counts
      map<unsigned, TeamMember> members;
    };

    map<unsigned, Candidate> candidates;

    // Only the teams that are not countries.
    map<string, TeamInfo> teams;

    size_t numBadNames = 0;
    size_t numCountries = 0;
    size_t numTeams = 0;
    size_t numGenders[3] = {};        // M, F, ?

    static string reorderName(const string& name);

    // First given-name key -> how many men and women have it.
    using GenderOfName = unordered_map<string, pair<unsigned, unsigned>>;

    void collectCandidates(
      const ResultsDB& resultsDB,
      const PlayerDB& playerDB);

    void chooseName(
      Candidate& cand,
      PlayerName& pn);

    void chooseCountry(
      Candidate& cand,
      const TeamCountries& teamCountries,
      const TagCodes& countries);

    void guessGender(
      Candidate& cand,
      const PlayerName& pn,
      const GenderOfName& genderOfName);

    void listTeamMembers(
      const ResultsDB& resultsDB,
      const PlayerDB& playerDB,
      const TagCodes& countries);


  public:

    void run(
      const ResultsDB& resultsDB,
      const PlayerDB& playerDB,
      const TagCodes& countries);

    string summary() const;

    bool writePlayers(const string& fname) const;

    bool writeTeams(const string& fname) const;
};
