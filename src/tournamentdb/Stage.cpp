/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "Stage.h"
#include "BBOSkips.h"
#include "YearDates.h"
#include "../util/FileErrors.h"
#include "../util/TagLines.h"
#include "../util/utils.h"


static const TagRules STAGE_RULES =
{
  "stage",
  {"YEAR", "DATE_START", "DATE_END", "STAGE", "MOVEMENT", "WEEKEND"},
  {},
  {"DATE_START", "DATE_END"}
};

// Any tag may appear in a BBO entry, and the TEAM ones repeat.
static const TagRules BBO_RULES =
{
  "BBO entry",
  {},
  {},
  {"BBONO", "DATE_ADDED", "BOARDS"}
};

// One-line paragraphs between BBO paragraphs, such as INSTANCE 1.
static const unordered_set<string_view> SUBHEADER_TAGS =
{
  "INSTANCE", "GROUP", "PLACE", "SECTION", "FLIGHT"
};


bool Stage::parse(
  const vector<string_view>& lines,
  const size_t lbegin,
  const size_t lend,
  const Lookups& lookups,
  BBOSkips& skips,
  size_t& numBBO,
  FileErrors& errors)
{
  const unsigned before = errors.count();

  vector<pair<size_t, size_t>> paras;
  splitParagraphs(lines, lbegin, lend, paras);

  if (paras.empty())
  {
    errors.report(lbegin + 1, "Empty stage");
    return false;
  }

  Stage::parseHeader(lines, paras[0].first, paras[0].second, errors);

  // Sub-headers and BBO paragraphs.  A sub-header applies to the BBO
  // files after it until the next one of its kind.
  SubHeaders subs;
  for (size_t p = 1; p < paras.size(); p++)
  {
    const auto [pbegin, pend] = paras[p];

    string_view tag, value;
    splitOnce(lines[pbegin], ' ', tag, value);

    if (SUBHEADER_TAGS.count(tag))
      Stage::parseSubHeader(lines, pbegin, pend, tag, value, subs, errors);
    else if (tag != "BBONO")
      errors.report(pbegin + 1, "Expected BBONO", lines[pbegin]);
    else
    {
      numBBO++;

      // A skipped entry is not checked further.
      if (! skips.skip(string(value)))
        Stage::parseBBO(lines, pbegin, pend, subs, lookups, errors);
    }
  }

  return errors.count() == before;
}


void Stage::parseHeader(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  FileErrors& errors)
{
  const unsigned before = errors.count();

  vector<TagLine> tagLines;
  readTags(lines, begin, end, begin + 1, STAGE_RULES, errors, tagLines);

  for (const auto& tl: tagLines)
  {
    if (readYearOrDate(tl, stageYear, range, errors))
      continue;

    if (tl.tag == "STAGE")
      stageName = tl.value;
    else if (tl.tag == "MOVEMENT")
      setOrReport(stageMovement, tl, errors, "Unknown MOVEMENT");
    else
      tagValues.emplace_back(tl.tag, tl.value);
  }

  if (errors.count() == before && ! range.valid())
    errors.report(begin + 1, "Stage DATE_END is before DATE_START",
      lines[begin]);
}


void Stage::parseSubHeader(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  const string_view tag,
  const string_view value,
  SubHeaders& subs,
  FileErrors& errors)
{
  if (end - begin != 1)
    errors.report(begin + 1, "Sub-header is not one line", lines[begin]);
  else if (value.empty())
    errors.report(begin + 1, "Empty sub-header", lines[begin]);
  else
    (tag == "INSTANCE" ? subs.instance :
     tag == "GROUP" ? subs.group :
     tag == "PLACE" ? subs.place :
     tag == "SECTION" ? subs.section : subs.flight) = value;
}


void Stage::parseBBO(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  const SubHeaders& subs,
  const Lookups& lookups,
  FileErrors& errors)
{
  vector<TagLine> tagLines;
  readTags(lines, begin, end, begin + 1, BBO_RULES, errors, tagLines);

  BBOFile file;
  if (! file.parse(tagLines, subs, lookups, errors))
    return;

  if (any_of(bboFiles.begin(), bboFiles.end(),
      [&file](const BBOFile& f) { return f.number() == file.number(); }))
  {
    errors.report(begin + 1, "BBONO repeated in the same stage" +
      (stageName.empty() ? string("") : " " + stageName), lines[begin]);
    return;
  }

  bboFiles.push_back(move(file));
}


const string& Stage::name() const
{
  return stageName;
}


const TournamentYear& Stage::year() const
{
  return stageYear;
}


const DateRange& Stage::dates() const
{
  return range;
}


const Movement& Stage::movement() const
{
  return stageMovement;
}


const vector<TagValue>& Stage::fields() const
{
  return tagValues;
}


const vector<BBOFile>& Stage::files() const
{
  return bboFiles;
}
