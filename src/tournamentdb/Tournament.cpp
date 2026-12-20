/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "Tournament.h"
#include "report.h"
#include "../util/utils.h"


static const unordered_set<string_view> HEADER_TAGS =
{
  "MEET", "MEET_ORDINAL", "TOURNAMENT_NAME", "ORDINAL",
  "ORIGIN", "ORGANIZATION", "ZONE", "COUNTRY", "REGION", "CITY",
  "LOCALITY", "CLUB", "SPONSOR", "PERSON",
  "FORM", "SCORING", "AGE", "GENDER",
  "YEAR", "DATE_START", "DATE_END"
};

static const vector<string_view> HEADER_MANDATORY =
{
  "TOURNAMENT_NAME", "SCORING", "FORM", "AGE", "GENDER"
};


bool Tournament::isHeaderTag(const string_view tag)
{
  return HEADER_TAGS.count(tag) > 0;
}


bool Tournament::parseHeader(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  TournamentYear& headerYear)
{
  vector<pair<size_t, size_t>> paras;
  splitParagraphs(lines, begin, end, paras);

  if (paras.size() != 1)
  {
    reportError(begin + 1, "Tournament header is not one paragraph");
    return false;
  }

  const auto [pbegin, pend] = paras[0];
  firstLineNo = pbegin + 1;

  bool ok = true;
  unordered_set<string_view> seen;

  for (size_t i = pbegin; i < pend; i++)
  {
    string_view tag, value;
    splitOnce(lines[i], ' ', tag, value);

    if (HEADER_TAGS.count(tag) == 0)
    {
      reportError(i + 1, "Unknown tournament tag", lines[i]);
      ok = false;
      continue;
    }

    if (tag != "CLUB" && ! seen.insert(tag).second)
    {
      reportError(i + 1, "Repeated tournament tag", lines[i]);
      ok = false;
      continue;
    }

    if (tag == "TOURNAMENT_NAME")
      tournamentName = value;
    else if (tag == "YEAR")
    {
      if (! headerYear.set(value))
      {
        reportError(i + 1, "Bad year", lines[i]);
        ok = false;
      }
    }
    else
    {
      if (tag == "DATE_START" || tag == "DATE_END")
      {
        if (! (tag == "DATE_START" ? range.setStart(value) :
            range.setEnd(value)))
        {
          reportError(i + 1, "Bad date", lines[i]);
          ok = false;
        }
      }
      else if (tag == "AGE" && ! tournamentAge.set(value))
      {
        reportError(i + 1, "Unknown AGE", lines[i]);
        ok = false;
      }
      else if (tag == "GENDER" && ! tournamentGender.set(value))
      {
        reportError(i + 1, "Unknown GENDER", lines[i]);
        ok = false;
      }
      else if (tag == "CITY")
        tournamentCity = value;
      tagValues.emplace_back(tag, value);
    }
  }

  for (const auto& tag: HEADER_MANDATORY)
  {
    if (seen.count(tag) == 0)
    {
      reportError(pbegin + 1, "Tournament lacks " + string(tag),
        lines[pbegin]);
      ok = false;
    }
  }

  return ok;
}


bool Tournament::parse(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  const unordered_set<string>& skips,
  unordered_set<string>& skipsSeen,
  size_t& numBBO)
{
  // Split at the dash lines: the header, then the stages.
  vector<size_t> cuts;
  cuts.push_back(begin);
  for (size_t i = begin; i < end; i++)
    if (isSeparator(lines[i], '-'))
      cuts.push_back(i);
  cuts.push_back(end);

  TournamentYear headerYear;
  bool ok = Tournament::parseHeader(lines, cuts[0], cuts[1], headerYear);

  if (cuts.size() == 2)
  {
    reportError(begin + 1, "Tournament has no stages");
    return false;
  }

  for (size_t c = 1; c + 1 < cuts.size(); c++)
  {
    Stage stage;
    if (! stage.parse(lines, cuts[c] + 1, cuts[c+1], skips, skipsSeen,
        numBBO))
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
    reportError(firstLineNo, "Tournament DATE_END is before DATE_START (" +
      tournamentName + ")");
    return false;
  }

  return Tournament::setYear(headerYear);
}


bool Tournament::setYear(const TournamentYear& headerYear)
{
  if (! headerYear.empty())
  {
    // The stages, if they have a year, must agree.
    for (const auto& stage: stageList)
    {
      if (! stage.year().empty() && stage.year() != headerYear)
      {
        reportError(firstLineNo, "Stage year " + stage.year().str() +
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
      reportError(firstLineNo, "Stage year " + sy.str() +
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
      reportError(firstLineNo,
        "No YEAR, and DATE_START " + range.start().str() +
        " and DATE_END " + range.end().str() +
        " are not in consecutive years (" + tournamentName + ")");
      return false;
    }
  }
  else if (numStageYears < stageList.size())
  {
    reportError(firstLineNo,
      "No YEAR in the tournament, and only in some of its stages (" +
      tournamentName + ")");
    return false;
  }

  if (! tournamentYear.setSpan(ymin, ymax))
  {
    reportError(firstLineNo, "Stage years " + to_string(ymin) +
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


const string& Tournament::city() const
{
  return tournamentCity;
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
    [](const Stage& stage) { return ! stage.bbonos().empty(); });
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
