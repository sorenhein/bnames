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

static const unordered_map<string_view, vector<string>> COUNTRY_GROUPS =
{
  {"Universal", {}},
  {"North America", {"U.S.A.", "Canada"}}
};


const vector<pair<string_view, vector<string> Team::*>> Team::listTags =
{
  {"CAPTAIN", &Team::teamCaptains},
  {"SPONSOR", &Team::teamSponsors},
  {"CLUB", &Team::teamClubs},
  {"UNIVERSITY", &Team::teamUniversities},
  {"ORGANIZATION", &Team::teamOrganizations},
  {"LOCALITY", &Team::teamLocalities},
  {"CITY", &Team::teamCities},
  {"REGION", &Team::teamRegions},
  {"ZONE", &Team::teamZones},
  {"ORIGIN", &Team::teamOrigins},
  {"FUN", &Team::teamFunNames},
  {"OTHER", &Team::teamOthers},
  {"FIRST", &Team::teamFirstNames},
  {"BOT", &Team::teamBots}
};


// Adds value to list unless it is already there.

static void addOnce(
  vector<string>& list,
  const string_view value)
{
  if (find(list.begin(), list.end(), value) == list.end())
    list.emplace_back(value);
}


bool Team::addCountry(
  const string& field,
  const string& name,
  const TagLine& tl,
  const TagCodes& countries,
  FileErrors& errors)
{
  const string code = (field == "nationality" ?
    countries.code("nationality", name) :
    countries.codeInFields({"display", "aliases"}, name));
  if (code.empty())
  {
    errors.report(tl.lineNo, field == "nationality" ?
      "Unknown nationality" : "Unknown country", tl.text);
    return false;
  }

  addOnce(countryCodes, code);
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

  for (const auto& [listTag, list]: listTags)
  {
    if (tag == listTag)
    {
      addOnce(this->*list, tl.value);
      return true;
    }
  }

  if (tag == "NATIONALITY")
    return Team::addCountry("nationality", string(tl.value), tl,
      countries, errors);

  if (tag != "COUNTRY")
  {
    tagValues.emplace_back(tag, tl.value);
    return true;
  }

  const auto it = COUNTRY_GROUPS.find(tl.value);
  if (it == COUNTRY_GROUPS.end())
    return Team::addCountry("country", string(tl.value), tl, countries,
      errors);

  bool ok = true;
  for (const auto& name: it->second)
    if (! Team::addCountry("country", name, tl, countries, errors))
      ok = false;
  return ok;
}


bool Team::empty() const
{
  for (const auto& [listTag, list]: listTags)
    if (! (this->*list).empty())
      return false;

  return countryCodes.empty() && teamAge.empty() &&
    teamGender.empty() && tagValues.empty();
}


const vector<string>& Team::countries() const
{
  return countryCodes;
}


const vector<string>& Team::captains() const
{
  return teamCaptains;
}


const vector<string>& Team::sponsors() const
{
  return teamSponsors;
}


const vector<string>& Team::clubs() const
{
  return teamClubs;
}


const vector<string>& Team::universities() const
{
  return teamUniversities;
}


const vector<string>& Team::organizations() const
{
  return teamOrganizations;
}


const vector<string>& Team::localities() const
{
  return teamLocalities;
}


const vector<string>& Team::cities() const
{
  return teamCities;
}


const vector<string>& Team::regions() const
{
  return teamRegions;
}


const vector<string>& Team::zones() const
{
  return teamZones;
}


const vector<string>& Team::origins() const
{
  return teamOrigins;
}


const vector<string>& Team::funNames() const
{
  return teamFunNames;
}


const vector<string>& Team::others() const
{
  return teamOthers;
}


const vector<string>& Team::firstNames() const
{
  return teamFirstNames;
}


const vector<string>& Team::bots() const
{
  return teamBots;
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
