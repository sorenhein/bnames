/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <vector>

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
    // skipped, and North America is U.S.A. and Canada.
    bool add(
      const string_view tag,
      const TagLine& tl,
      const TagCodes& countries,
      FileErrors& errors);

    bool empty() const;

    const vector<string>& countries() const;
    const vector<TagValue>& fields() const;
};
