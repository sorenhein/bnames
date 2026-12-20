/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "Stage.h"
#include "Age.h"
#include "Gender.h"
#include "TournamentYear.h"
#include "../util/DateRange.h"

using namespace std;

class BBOSkips;
class TagCodes;
class FileErrors;


// One tournament: a header paragraph, then stages after dash lines.

class Tournament
{
  private:

    string tournamentName;              // TOURNAMENT_NAME, first key

    // Second key.  Usually YEAR, e.g. 2012.  A season over two years
    // without a YEAR in the header is 2012-13 (or 1999-2000), and so is
    // a tournament with no YEAR at all whose dates span New Year.  If
    // several tournaments have the same name and year, TournamentDB
    // makes them 2012A, 2012B and so on.
    TournamentYear tournamentYear;

    // The header's DATE_START and DATE_END, each taken from the stages
    // if absent.
    DateRange range;

    // The tightest range covering all stages, ignoring the header.
    DateRange stagesRange;

    Age tournamentAge;                  // AGE (mandatory)
    Gender tournamentGender;            // GENDER (mandatory)
    string tournamentCountry;           // COUNTRY as a three-letter code
                                        // from countries.txt, or empty
    string tournamentCity;              // CITY, empty if none
    size_t firstLineNo = 0;             // Where the tournament starts

    // The other header tags as written, e.g. SCORING, FORM, AGE, GENDER
    // (mandatory), MEET, COUNTRY, CITY.  A tag may repeat (CLUB).
    vector<TagValue> tagValues;

    vector<Stage> stageList;

    bool parseHeader(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      const TagCodes& countries,
      TournamentYear& headerYear,
      FileErrors& errors);

    bool setYear(
      const TournamentYear& headerYear,
      FileErrors& errors);


  public:

    // True for a tag that may start a tournament header.
    static bool isHeaderTag(const string_view tag);

    // Parses lines [begin, end), up to but not including the line of
    // '='.  COUNTRY is looked up in countries by display name or
    // alias.  Skips and numBBO are as for Stage::parse.
    bool parse(
      const vector<string_view>& lines,
      const size_t begin,
      const size_t end,
      const TagCodes& countries,
      BBOSkips& skips,
      size_t& numBBO,
      FileErrors& errors);

    void setLetter(const char c);

    const string& name() const;
    const TournamentYear& year() const;
    const DateRange& dates() const;
    const DateRange& stagesDates() const;
    const Age& age() const;
    const Gender& gender() const;
    const string& country() const;
    const string& city() const;
    size_t lineNo() const;
    const vector<TagValue>& fields() const;
    const vector<Stage>& stages() const;

    // Some stage has a BBO number that was not skipped.
    bool hasBBOs() const;

    // The order of tournaments with the same name and year: DATE_START,
    // DATE_END, AGE, GENDER, CITY.
    bool precedes(const Tournament& other) const;

    // Same AGE, GENDER and CITY, and the stages overlap in time.
    // Such tournaments cannot be told apart.
    bool clashes(const Tournament& other) const;

    // "Bermuda Bowl 1995".
    string str() const;
};
