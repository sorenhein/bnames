/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <unordered_map>

using namespace std;

class TagCodes;


// What the place of a result name says about the player.

// The country code of a team whose name is (or starts with) a country:
// POLAND U21 A, USA2, TURKIYE WOMEN, HONG KONG CHINA.  "" otherwise.
string teamCountryCode(
  const string& team,
  const TagCodes& countries);

// The same, remembered per team, as the same teams come up many
// times.  An empty team has no country.
class TeamCountries
{
  private:

    const TagCodes& countries;
    mutable unordered_map<string, string> codes;

  public:

    explicit TeamCountries(const TagCodes& countryCodes);

    const string& code(const string& team) const;
};

// A women's event, by its name or the team's: Venice Cup, U26W, GIRLS.
bool isWomensEvent(
  const string& tournament,
  const string& team);

// The first year of 2019 or 2016-17, or 0.
unsigned resultYear(const string& year);
