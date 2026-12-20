/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "Stage.h"
#include "BBOSkips.h"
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

  // The stage header.
  const auto [hbegin, hend] = paras[0];
  vector<TagLine> tagLines;
  readTags(lines, hbegin, hend, hbegin + 1, STAGE_RULES, errors, tagLines);

  for (const auto& tl: tagLines)
  {
    if (tl.tag == "YEAR")
    {
      if (! stageYear.set(tl.value))
        errors.report(tl.lineNo, "Bad year", tl.text);
    }
    else if (tl.tag == "DATE_START" || tl.tag == "DATE_END")
    {
      if (! (tl.tag == "DATE_START" ? range.setStart(tl.value) :
          range.setEnd(tl.value)))
        errors.report(tl.lineNo, "Bad date", tl.text);
    }
    else if (tl.tag == "STAGE")
      stageName = tl.value;
    else if (tl.tag == "MOVEMENT")
    {
      if (! stageMovement.set(tl.value))
        errors.report(tl.lineNo, "Unknown MOVEMENT", tl.text);
    }
    else
      tagValues.emplace_back(tl.tag, tl.value);
  }

  if (errors.count() == before && ! range.valid())
    errors.report(hbegin + 1, "Stage DATE_END is before DATE_START",
      lines[hbegin]);

  // Sub-headers and BBO paragraphs.  A sub-header applies to the BBO
  // files after it until the next one of its kind.
  SubHeaders subs;
  for (size_t p = 1; p < paras.size(); p++)
  {
    const auto [pbegin, pend] = paras[p];

    string_view tag, value;
    splitOnce(lines[pbegin], ' ', tag, value);

    if (SUBHEADER_TAGS.count(tag))
    {
      if (pend - pbegin != 1)
        errors.report(pbegin + 1, "Sub-header is not one line",
          lines[pbegin]);
      else if (value.empty())
        errors.report(pbegin + 1, "Empty sub-header", lines[pbegin]);
      else
        (tag == "INSTANCE" ? subs.instance :
         tag == "GROUP" ? subs.group :
         tag == "PLACE" ? subs.place :
         tag == "SECTION" ? subs.section : subs.flight) = value;
      continue;
    }

    if (tag != "BBONO")
    {
      errors.report(pbegin + 1, "Expected BBONO", lines[pbegin]);
      continue;
    }

    numBBO++;

    // A skipped entry is not checked further.
    if (skips.skip(string(value)))
      continue;

    BBOFile file;
    readTags(lines, pbegin, pend, pbegin + 1, BBO_RULES, errors, tagLines);
    if (! file.parse(tagLines, subs, lookups, errors))
      continue;

    if (any_of(bboFiles.begin(), bboFiles.end(),
        [&file](const BBOFile& f) { return f.number() == file.number(); }))
    {
      errors.report(pbegin + 1, "BBONO repeated in the same stage" +
        (stageName.empty() ? string("") : " " + stageName),
        lines[pbegin]);
      continue;
    }

    bboFiles.push_back(move(file));
  }

  return errors.count() == before;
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
