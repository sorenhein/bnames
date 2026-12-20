/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <unordered_map>

#include "Team.h"
#include "../tags/TagCodes.h"
#include "../util/FileErrors.h"


// Team COUNTRY values that are not one country.  Universal is skipped,
// and North America stands for two countries.

static const unordered_map<string_view, vector<string>> TEAM_REGIONS =
{
  {"Universal", {}},
  {"North America", {"U.S.A.", "Canada"}}
};


bool Team::addCountry(
  const string& name,
  const TagLine& tl,
  const TagCodes& countries,
  FileErrors& errors)
{
  const string code = countries.codeInFields({"display", "aliases"}, name);
  if (code.empty())
  {
    errors.report(tl.lineNo, "Unknown country", tl.text);
    return false;
  }

  // A country is only kept once.
  if (find(countryCodes.begin(), countryCodes.end(), code) ==
      countryCodes.end())
    countryCodes.push_back(code);
  return true;
}


bool Team::add(
  const string_view tag,
  const TagLine& tl,
  const TagCodes& countries,
  FileErrors& errors)
{
  if (tag == "AGE" || tag == "GENDER")
  {
    const bool isAge = (tag == "AGE");
    if (isAge ? ! teamAge.empty() : ! teamGender.empty())
    {
      errors.report(tl.lineNo, "Repeated team tag", tl.text);
      return false;
    }

    if (isAge ? ! teamAge.set(tl.value) : ! teamGender.set(tl.value))
    {
      errors.report(tl.lineNo, isAge ? "Unknown AGE" : "Unknown GENDER",
        tl.text);
      return false;
    }
    return true;
  }

  if (tag != "COUNTRY")
  {
    tagValues.emplace_back(tag, tl.value);
    return true;
  }

  const auto it = TEAM_REGIONS.find(tl.value);
  if (it == TEAM_REGIONS.end())
    return Team::addCountry(string(tl.value), tl, countries, errors);

  bool ok = true;
  for (const auto& name: it->second)
    if (! Team::addCountry(name, tl, countries, errors))
      ok = false;
  return ok;
}


bool Team::empty() const
{
  return countryCodes.empty() && teamAge.empty() &&
    teamGender.empty() && tagValues.empty();
}


const vector<string>& Team::countries() const
{
  return countryCodes;
}


const Age& Team::age() const
{
  return teamAge;
}


const Gender& Team::gender() const
{
  return teamGender;
}


const vector<TagValue>& Team::fields() const
{
  return tagValues;
}
