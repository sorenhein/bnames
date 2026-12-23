/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <regex>
#include <unordered_set>

#include "ResultContext.h"
#include "../tags/TagCodes.h"
#include "../util/utils.h"


namespace
{
  // Team words that say nothing about the country: POLAND U21 A,
  // TURKIYE WOMEN, TEAM CANADA.
  const unordered_set<string> TEAM_NOISE =
  {
    "TEAM", "THE", "WOMEN", "OPEN", "GIRLS", "SENIORS", "JUNIORS",
    "MIXED", "LADIES"
  };

  // A count suffix and an age group run on: USA2, USA2U26W.
  const regex TEAM_SUFFIX("^(.*?[A-Z.])[0-9]*(U[0-9]+W?)?$");
  const regex AGE_WORD("^U[0-9]+W?$");
  const regex WOMEN_AGE("U[0-9]+W$");

  // "HONG KONG" -> "Hong Kong".
  string titleCase(const string& s)
  {
    string t = lowerAscii(s);
    bool start = true;
    for (char& c: t)
    {
      if (start && c >= 'a' && c <= 'z')
        c = static_cast<char>(c - 'a' + 'A');
      start = (c == ' ' || c == '-');
    }
    return t;
  }


  // The code of a country, or "".
  string lookupCountry(
    const string& phrase,
    const TagCodes& countries,
    const bool byCode)
  {
    string dir = lowerAscii(phrase);
    replace(dir.begin(), dir.end(), ' ', '_');

    string code = countries.code("dir", dir);
    if (code.empty())
      code = countries.codeInFields({"display", "aliases", "nationality"},
        titleCase(phrase));
    if (code.empty())
      code = countries.codeInFields({"display", "aliases"}, phrase);
    if (code.empty() && byCode)
    {
      if (countries.hasCode(phrase))
        code = phrase;
      else
        code = countries.code("wbf", phrase);
    }

    return code;
  }
}


TeamCountries::TeamCountries(const TagCodes& countryCodes):
  countries(countryCodes)
{
}


const string& TeamCountries::code(const string& team) const
{
  auto it = codes.find(team);
  if (it == codes.end())
    it = codes.emplace(team,
      team.empty() ? "" : teamCountryCode(team, countries)).first;
  return it->second;
}


bool isWomensEvent(
  const string& tournament,
  const string& team)
{
  if (tournament.find("Women") != string::npos ||
      tournament.find("Venice Cup") != string::npos ||
      tournament.find("Ladies") != string::npos)
    return true;

  vector<string_view> words;
  splitWords(team, words);
  for (const auto& w: words)
  {
    if (w == "WOMEN" || w == "GIRLS" || w == "LADIES")
      return true;
    if (regex_search(string(w), WOMEN_AGE))
      return true;
  }
  return false;
}


unsigned resultYear(const string& year)
{
  unsigned y = 0;
  if (year.size() >= 4 && parseUnsigned(year.substr(0, 4), y))
    return y;
  return 0;
}


string teamCountryCode(
  const string& team,
  const TagCodes& countries)
{
  vector<string_view> raw;
  splitWords(team, raw);

  vector<string> words;
  for (const auto& rw: raw)
  {
    string w = upperAscii(string(rw));
    if (TEAM_NOISE.contains(w) || regex_match(w, AGE_WORD) ||
        isDigits(w) || (w.size() == 1 && w[0] >= 'A' && w[0] <= 'Z'))
      continue;

    smatch m;
    if (regex_match(w, m, TEAM_SUFFIX))
      w = m[1].str();
    words.push_back(w);
  }

  // The longest run of leading words that is a country.  A code such
  // as ITA or HKG counts only as the first of several words, as a team
  // name of three letters is often something else.
  for (size_t n = words.size(); n > 0; n--)
  {
    string phrase;
    for (size_t i = 0; i < n; i++)
      phrase += (i ? " " : "") + words[i];

    const string c = lookupCountry(phrase, countries,
      n == 1 && words.size() > 1);
    if (! c.empty())
      return c;
  }
  return "";
}


