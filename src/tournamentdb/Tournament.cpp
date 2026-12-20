/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "Tournament.h"
#include "BBOSkips.h"
#include "../tags/TagCodes.h"
#include "../util/FileErrors.h"
#include "../util/TagLines.h"
#include "../util/utils.h"


static const TagRules HEADER_RULES =
{
  "tournament",
  {
    "MEET", "MEET_ORDINAL", "TOURNAMENT_NAME", "ORDINAL",
    "ORIGIN", "ORGANIZATION", "ZONE", "COUNTRY", "REGION", "CITY",
    "LOCALITY", "CLUB", "SPONSOR", "PERSON",
    "FORM", "SCORING", "AGE", "GENDER",
    "YEAR", "DATE_START", "DATE_END"
  },
  {"CLUB"},
  {"TOURNAMENT_NAME", "SCORING", "FORM", "AGE", "GENDER"}
};


bool Tournament::isHeaderTag(const string_view tag)
{
  return HEADER_RULES.known.count(tag) > 0;
}


bool Tournament::parseHeader(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  const Lookups& lookups,
  TournamentYear& headerYear,
  FileErrors& errors)
{
  vector<pair<size_t, size_t>> paras;
  splitParagraphs(lines, begin, end, paras);

  if (paras.size() != 1)
  {
    errors.report(begin + 1, "Tournament header is not one paragraph");
    return false;
  }

  const unsigned before = errors.count();
  const auto [pbegin, pend] = paras[0];
  firstLineNo = pbegin + 1;

  vector<TagLine> tagLines;
  readTags(lines, pbegin, pend, firstLineNo, HEADER_RULES, errors,
    tagLines);

  for (const auto& tl: tagLines)
  {
    if (tl.tag == "TOURNAMENT_NAME")
      tournamentName = tl.value;
    else if (tl.tag == "YEAR")
    {
      if (! headerYear.set(tl.value))
        errors.report(tl.lineNo, "Bad year", tl.text);
    }
    else if (tl.tag == "DATE_START" || tl.tag == "DATE_END")
    {
      if (! (tl.tag == "DATE_START" ? range.setStart(tl.value) :
          range.setEnd(tl.value)))
        errors.report(tl.lineNo, "Bad date", tl.text);
    }
    else if (tl.tag == "AGE")
    {
      if (! tournamentAge.set(tl.value))
        errors.report(tl.lineNo, "Unknown AGE", tl.text);
    }
    else if (tl.tag == "GENDER")
    {
      if (! tournamentGender.set(tl.value))
        errors.report(tl.lineNo, "Unknown GENDER", tl.text);
    }
    else if (tl.tag == "COUNTRY")
    {
      tournamentCountry = lookups.countries.codeInFields(
        {"display", "aliases"}, string(tl.value));
      if (tournamentCountry.empty())
        errors.report(tl.lineNo, "Unknown country", tl.text);
    }
    else if (tl.tag == "CITY")
      tournamentCity = tl.value;
    else if (tl.tag == "FORM")
    {
      if (! tournamentForm.set(tl.value))
        errors.report(tl.lineNo, "Unknown FORM", tl.text);
    }
    else if (tl.tag == "SCORING")
    {
      if (! tournamentScoring.set(tl.value))
        errors.report(tl.lineNo, "Unknown SCORING", tl.text);
    }
    else if (tl.tag == "ZONE")
    {
      if (! tournamentZone.set(tl.value))
        errors.report(tl.lineNo, "Unknown ZONE", tl.text);
    }
    else if (tl.tag == "ORIGIN")
    {
      if (! tournamentOrigin.set(tl.value))
        errors.report(tl.lineNo, "Unknown ORIGIN", tl.text);
    }
    else if (tl.tag == "ORGANIZATION")
    {
      if (! tournamentOrganization.set(tl.value, lookups.organizations))
        errors.report(tl.lineNo, "Unknown ORGANIZATION", tl.text);
    }
    else
      tagValues.emplace_back(tl.tag, tl.value);
  }

  return errors.count() == before;
}


bool Tournament::parse(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  const Lookups& lookups,
  BBOSkips& skips,
  size_t& numBBO,
  FileErrors& errors)
{
  // Split at the dash lines: the header, then the stages.
  vector<size_t> cuts;
  cuts.push_back(begin);
  for (size_t i = begin; i < end; i++)
    if (isSeparator(lines[i], '-'))
      cuts.push_back(i);
  cuts.push_back(end);

  TournamentYear headerYear;
  bool ok = Tournament::parseHeader(lines, cuts[0], cuts[1], lookups,
    headerYear, errors);

  if (cuts.size() == 2)
  {
    errors.report(begin + 1, "Tournament has no stages");
    return false;
  }

  for (size_t c = 1; c + 1 < cuts.size(); c++)
  {
    Stage stage;
    if (! stage.parse(lines, cuts[c] + 1, cuts[c+1], lookups, skips,
        numBBO, errors))
      ok = false;
    stageList.push_back(move(stage));
  }

  if (! ok)
    return false;

  for (const auto& stage: stageList)
    stagesRange.extend(stage.dates());

  // The header's dates win, and the stages fill in the rest.
  range.fillFrom(stagesRange);
  if (! range.valid())
  {
    errors.report(firstLineNo, "Tournament DATE_END is before DATE_START (" +
      tournamentName + ")");
    return false;
  }

  return Tournament::setYear(headerYear, errors);
}


bool Tournament::setYear(
  const TournamentYear& headerYear,
  FileErrors& errors)
{
  if (! headerYear.empty())
  {
    // The stages, if they have a year, must agree.
    for (const auto& stage: stageList)
    {
      if (! stage.year().empty() && stage.year() != headerYear)
      {
        errors.report(firstLineNo, "Stage year " + stage.year().str() +
          " differs from tournament year " + headerYear.str());
        return false;
      }
    }
    tournamentYear = headerYear;
    return true;
  }

  // Otherwise the stages may give the year, and there may be two
  // consecutive ones for a season.
  size_t numStageYears = 0;
  unsigned ymin = 0, ymax = 0;
  for (const auto& stage: stageList)
  {
    const TournamentYear& sy = stage.year();
    if (sy.empty())
      continue;

    if (sy.hasLetter())
    {
      errors.report(firstLineNo, "Stage year " + sy.str() +
        " is not a plain year (" + tournamentName + ")");
      return false;
    }

    numStageYears++;
    if (ymin == 0 || sy.first() < ymin)
      ymin = sy.first();
    if (sy.first() > ymax)
      ymax = sy.first();
  }

  if (numStageYears == 0)
  {
    // With no YEAR at all, the tournament must span New Year.
    ymin = range.start().year();
    ymax = range.end().year();
    if (ymax != ymin + 1)
    {
      errors.report(firstLineNo,
        "No YEAR, and DATE_START " + range.start().str() +
        " and DATE_END " + range.end().str() +
        " are not in consecutive years (" + tournamentName + ")");
      return false;
    }
  }
  else if (numStageYears < stageList.size())
  {
    errors.report(firstLineNo,
      "No YEAR in the tournament, and only in some of its stages (" +
      tournamentName + ")");
    return false;
  }

  if (! tournamentYear.setSpan(ymin, ymax))
  {
    errors.report(firstLineNo, "Stage years " + to_string(ymin) +
      " to " + to_string(ymax) + " are more than a season (" +
      tournamentName + ")");
    return false;
  }

  return true;
}


void Tournament::setLetter(const char c)
{
  tournamentYear.setLetter(c);
}


const string& Tournament::name() const
{
  return tournamentName;
}


const TournamentYear& Tournament::year() const
{
  return tournamentYear;
}


const DateRange& Tournament::dates() const
{
  return range;
}


const DateRange& Tournament::stagesDates() const
{
  return stagesRange;
}


const Age& Tournament::age() const
{
  return tournamentAge;
}


const Gender& Tournament::gender() const
{
  return tournamentGender;
}


const string& Tournament::country() const
{
  return tournamentCountry;
}


const string& Tournament::city() const
{
  return tournamentCity;
}


const Form& Tournament::form() const
{
  return tournamentForm;
}


const Scoring& Tournament::scoring() const
{
  return tournamentScoring;
}


const Zone& Tournament::zone() const
{
  return tournamentZone;
}


const Origin& Tournament::origin() const
{
  return tournamentOrigin;
}


const Organization& Tournament::organization() const
{
  return tournamentOrganization;
}


size_t Tournament::lineNo() const
{
  return firstLineNo;
}


const vector<TagValue>& Tournament::fields() const
{
  return tagValues;
}


const vector<Stage>& Tournament::stages() const
{
  return stageList;
}


bool Tournament::hasBBOs() const
{
  return any_of(stageList.begin(), stageList.end(),
    [](const Stage& stage) { return ! stage.files().empty(); });
}


bool Tournament::precedes(const Tournament& other) const
{
  if (range != other.range)
    return range < other.range;
  if (tournamentAge != other.tournamentAge)
    return tournamentAge < other.tournamentAge;
  if (tournamentGender != other.tournamentGender)
    return tournamentGender < other.tournamentGender;
  return tournamentCity < other.tournamentCity;
}


bool Tournament::clashes(const Tournament& other) const
{
  return tournamentAge == other.tournamentAge &&
    tournamentGender == other.tournamentGender &&
    tournamentCity == other.tournamentCity &&
    stagesRange.overlaps(other.stagesRange);
}


string Tournament::str() const
{
  return tournamentName + " " + tournamentYear.str();
}
