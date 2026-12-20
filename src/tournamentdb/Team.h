/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <vector>

#include "Age.h"
#include "Gender.h"
#include "../util/TagLines.h"

using namespace std;

class TagCodes;
class FileErrors;


// One team of a BBO file, from its TEAM1_ or TEAM2_ tags with the
// prefix removed: TEAM1_COUNTRY Canada is COUNTRY Canada of team 1.

class Team
{
  private:

    // COUNTRY as three-letter codes from countries.txt, each once, in
    // the order given.  A mixed team may have several.
    vector<string> countryCodes;

    // CAPTAIN, SPONSOR, CLUB, UNIVERSITY, ORGANIZATION, LOCALITY, CITY,
    // REGION, ZONE, ORIGIN, FUN, OTHER, FIRST, NATIONALITY and BOT as
    // written, each value once, in the order given.  A team may have
    // several.
    vector<string> teamCaptains;
    vector<string> teamSponsors;
    vector<string> teamClubs;
    vector<string> teamUniversities;
    vector<string> teamOrganizations;
    vector<string> teamLocalities;
    vector<string> teamCities;
    vector<string> teamRegions;
    vector<string> teamZones;
    vector<string> teamOrigins;
    vector<string> teamFunNames;        // FUN, a team name such as Titans
    vector<string> teamOthers;          // OTHER
    vector<string> teamFirstNames;      // FIRST, a player's first name
    vector<string> teamNationalities;   // NATIONALITY, e.g. Dutch
    vector<string> teamBots;            // BOT, a robot such as GIB

    // The tags kept in the lists above.
    static const vector<pair<string_view, vector<string> Team::*>>
      listTags;

    Age teamAge;                        // AGE, empty if none
    Gender teamGender;                  // GENDER, empty if none

    // The other tags as written, e.g. {"CAPTAIN", "Smith"}.  A tag may
    // repeat.
    vector<TagValue> tagValues;

    bool addCountry(
      const string& name,
      const TagLine& tl,
      const TagCodes& countries,
      FileErrors& errors);

  public:

    // tag is without the TEAMn_ prefix.  COUNTRY is looked up in
    // countries by display name or alias.  COUNTRY Universal is
    // skipped, and North America is U.S.A. and Canada.  AGE and
    // GENDER may each appear once.  The list tags above may repeat.
    bool add(
      const string_view tag,
      const TagLine& tl,
      const TagCodes& countries,
      FileErrors& errors);

    bool empty() const;

    const vector<string>& countries() const;
    const vector<string>& captains() const;
    const vector<string>& sponsors() const;
    const vector<string>& clubs() const;
    const vector<string>& universities() const;
    const vector<string>& organizations() const;
    const vector<string>& localities() const;
    const vector<string>& cities() const;
    const vector<string>& regions() const;
    const vector<string>& zones() const;
    const vector<string>& origins() const;
    const vector<string>& funNames() const;
    const vector<string>& others() const;
    const vector<string>& firstNames() const;
    const vector<string>& nationalities() const;
    const vector<string>& bots() const;
    const Age& age() const;
    const Gender& gender() const;
    const vector<TagValue>& fields() const;
};
