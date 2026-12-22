/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <fstream>
#include <regex>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

#include "NewPlayers.h"
#include "ResultContext.h"
#include "../playerdb/PlayerDB.h"
#include "../results/ResultsDB.h"
#include "../tags/TagCodes.h"
#include "../util/Fold.h"
#include "../util/utils.h"


namespace
{
  struct GenderCount
  {
    unsigned male = 0;
    unsigned female = 0;
  };


  // A surname word in the results: capitals and no small letters.
  bool isCapsWord(const string_view w)
  {
    bool upper = false;
    for (const char c: w)
    {
      if (c >= 'a' && c <= 'z')
        return false;
      if (c >= 'A' && c <= 'Z')
        upper = true;
    }
    return upper;
  }


  // The key of the first given name, or "" if there is none.
  string firstGivenKey(const PlayerName& name)
  {
    for (const auto& part: name.getParts())
      if (part.role == NameRole::GIVEN)
        return part.key;
    return "";
  }


}


string NewPlayers::reorderName(const string& name)
{
  vector<string_view> words;
  splitWords(name, words);

  size_t numCaps = 0;
  while (numCaps < words.size() && isCapsWord(words[numCaps]))
    numCaps++;

  string given, surname;
  auto add = [](string& s, const string_view w)
  {
    if (! s.empty())
      s += ' ';
    s += w;
  };

  if (numCaps == 0 || numCaps == words.size())
  {
    // Not SURNAME Given: leave it as it is.
    for (const auto& w: words)
      add(given, w);
    return given;
  }

  for (size_t i = 0; i < numCaps; i++)
    add(surname, words[i]);

  bool join = false;
  for (size_t i = numCaps; i < words.size(); i++)
  {
    const string_view w = words[i];
    if (w == "-" && ! given.empty())
    {
      // Christos - Efraim -> Christos-Efraim.
      join = true;
      continue;
    }

    // A lone letter is an initial and gets a dot.
    const string word = (w.size() == 1 && isalpha(w[0]) ?
      string(w) + "." : string(w));
    if (join)
      given += "-" + word;
    else
      add(given, word);
    join = false;
  }

  return given + " " + surname;
}


void NewPlayers::run(
  const ResultsDB& resultsDB,
  const PlayerDB& playerDB,
  const TagCodes& countries)
{
  candidates.clear();
  teams.clear();
  numBadNames = numCountries = numTeams = 0;
  fill(begin(numGenders), end(numGenders), 0);

  // The numbers that are not in the EBL file, with their names, teams
  // and events.
  for (const auto& node: resultsDB.list())
  {
    for (const auto& rn: node.names)
    {
      unsigned ebl;
      if (rn.code != "EBL" || ! parseUnsigned(rn.number, ebl))
        continue;

      bool old;
      if (playerDB.find(ebl, old))
        continue;

      Candidate& cand = candidates[ebl];
      cand.ebl = ebl;
      cand.names[rn.name]++;
      if (! rn.team.empty())
        cand.teams[rn.team]++;
      if (isWomensEvent(node.tournament, rn.team))
        cand.women = true;
    }
  }

  // How each first given name is split by gender in the EBL file.
  unordered_map<string, GenderCount> genderOfName;
  for (const auto& [ebl, player]: playerDB.list())
  {
    const string key = firstGivenKey(player.name());
    if (key.empty())
      continue;
    if (player.gender().isMale())
      genderOfName[key].male++;
    else if (player.gender().isFemale())
      genderOfName[key].female++;
  }

  map<string, string> teamCountry;    // Team as written -> country
  auto countryOf = [&](const string& team) -> const string&
  {
    auto it = teamCountry.find(team);
    if (it == teamCountry.end())
      {
      const string code = teamCountryCode(team, countries);
      it = teamCountry.emplace(team, code.empty() ? "" :
        countries.lookup(code, "display")).first;
    }
    return it->second;
  };

  for (auto& [ebl, cand]: candidates)
  {
    // The most frequent name, and the longer one on a tie.
    string best;
    unsigned bestCount = 0;
    for (const auto& [name, count]: cand.names)
    {
      if (count > bestCount ||
          (count == bestCount && name.size() > best.size()))
      {
        best = name;
        bestCount = count;
      }
    }
    cand.name = NewPlayers::reorderName(best);

    PlayerName pn;
    string error;
    cand.nameOK = pn.parse(cand.name, error);
    if (! cand.nameOK)
      numBadNames++;

    // The most frequent team that is a country, otherwise the most
    // frequent team as written.
    string bestCountry, bestTeam;
    unsigned countryCount = 0, teamCount = 0;
    for (const auto& [team, count]: cand.teams)
    {
      const string& c = countryOf(team);
      if (! c.empty() && count > countryCount)
      {
        bestCountry = c;
        countryCount = count;
      }
      if (count > teamCount)
      {
        bestTeam = team;
        teamCount = count;
      }
    }

    if (! bestCountry.empty())
    {
      cand.country = bestCountry;
      numCountries++;
    }
    else if (! bestTeam.empty())
    {
      cand.country = bestTeam;
      numTeams++;
      teams[bestTeam];
    }
    else
      cand.country = "?";

    // Gender.
    if (cand.women)
      cand.gender = "F";
    else
    {
      cand.gender = "?";
      if (cand.nameOK)
      {
        auto it = genderOfName.find(firstGivenKey(pn));
        if (it != genderOfName.end())
        {
          const GenderCount& gc = it->second;
          if (gc.male >= 2 && gc.female * 10 <= gc.male)
            cand.gender = "M";
          else if (gc.female >= 2 && gc.male * 10 <= gc.female)
            cand.gender = "F";
        }
      }
    }
    numGenders[cand.gender == "M" ? 0 : (cand.gender == "F" ? 1 : 2)]++;
  }

  // All players of the teams that are not countries.
  for (const auto& node: resultsDB.list())
  {
    for (const auto& rn: node.names)
    {
      auto it = teams.find(rn.team);
      if (it == teams.end())
        continue;

      TeamInfo& info = it->second;
      info.places[node.header()]++;

      unsigned ebl;
      if (rn.code != "EBL" || ! parseUnsigned(rn.number, ebl))
        continue;

      TeamMember& member = info.members[ebl];
      if (member.ebl)
        continue;

      member.ebl = ebl;
      member.name = rn.name;

      bool old;
      const Player * player = playerDB.find(ebl, old);
      if (player)
        member.country = countries.lookup(player->country(), "display");
    }
  }
}


string NewPlayers::summary() const
{
  ostringstream ss;
  ss << candidates.size() << " EBL numbers not in the EBL file: " <<
    numCountries << " with a country from the team, " <<
    numTeams << " with a team name, " <<
    (candidates.size() - numCountries - numTeams) << " with neither\n";
  ss << "Gender guessed as M " << numGenders[0] << ", F " <<
    numGenders[1] << ", ? " << numGenders[2] << "\n";
  if (numBadNames)
    ss << numBadNames << " names do not parse as EBL names\n";
  return ss.str();
}


bool NewPlayers::writePlayers(const string& fname) const
{
  ofstream out(fname);
  if (! out)
    return false;

  for (const auto& [ebl, cand]: candidates)
  {
    out << "NAME " << cand.name << "\n";
    out << "COUNTRY " << cand.country << "\n";
    out << "EBL " << ebl << "\n";
    out << "GENDER " << cand.gender << "\n\n";
  }

  return static_cast<bool>(out);
}


bool NewPlayers::writeTeams(const string& fname) const
{
  ofstream out(fname);
  if (! out)
    return false;

  out << "# The teams of new EBL numbers that are not countries, with " <<
    "all their players.\n";
  out << "# Made by names, and rewritten on each run.\n";
  out << "# Each player: EBL number | name in the results | " <<
    "country in the EBL file, or NEW\n";

  for (const auto& [team, info]: teams)
  {
    map<string, unsigned> byCountry;
    for (const auto& [ebl, member]: info.members)
      if (! member.country.empty())
        byCountry[member.country]++;

    vector<pair<string, unsigned>> sorted(byCountry.begin(),
      byCountry.end());
    sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b)
    {
      return a.second != b.second ? a.second > b.second : a.first < b.first;
    });

    out << "\n## " << team << "\n";
    for (const auto& [place, count]: info.places)
      out << "In " << place << "\n";

    out << "Countries:";
    if (sorted.empty())
      out << " none known";
    for (size_t i = 0; i < sorted.size(); i++)
      out << (i ? ", " : " ") << sorted[i].first << " " << sorted[i].second;
    out << "\n";

    for (const auto& [ebl, member]: info.members)
      out << ebl << " | " << member.name << " | " <<
        (member.country.empty() ? "NEW" : member.country) << "\n";
  }

  return static_cast<bool>(out);
}
