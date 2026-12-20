/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "Stage.h"
#include "report.h"
#include "../util/utils.h"


static const unordered_set<string_view> STAGE_TAGS =
{
  "YEAR", "DATE_START", "DATE_END", "STAGE", "MOVEMENT", "WEEKEND"
};

// One-line paragraphs between BBO paragraphs, such as INSTANCE 1.
static const unordered_set<string_view> SUBHEADER_TAGS =
{
  "INSTANCE", "GROUP", "PLACE", "SECTION", "FLIGHT"
};

static const vector<string_view> BBO_MANDATORY =
{
  "BBONO", "DATE_ADDED", "BOARDS"
};


bool Stage::parse(
  const vector<string_view>& lines,
  const size_t lbegin,
  const size_t lend,
  const unordered_set<string>& skips,
  unordered_set<string>& skipsSeen,
  size_t& numBBO)
{
  vector<pair<size_t, size_t>> paras;
  splitParagraphs(lines, lbegin, lend, paras);

  if (paras.empty())
  {
    reportError(lbegin + 1, "Empty stage");
    return false;
  }

  bool ok = true;

  // The stage header.
  const auto [hbegin, hend] = paras[0];
  unordered_set<string_view> seen;

  for (size_t i = hbegin; i < hend; i++)
  {
    string_view tag, value;
    splitOnce(lines[i], ' ', tag, value);

    if (STAGE_TAGS.count(tag) == 0)
    {
      reportError(i + 1, "Unknown stage tag", lines[i]);
      ok = false;
      continue;
    }

    if (! seen.insert(tag).second)
    {
      reportError(i + 1, "Repeated stage tag", lines[i]);
      ok = false;
      continue;
    }

    if (tag == "YEAR")
    {
      if (! stageYear.set(value))
      {
        reportError(i + 1, "Bad year", lines[i]);
        ok = false;
      }
    }
    else if (tag == "DATE_START" || tag == "DATE_END")
    {
      if (! (tag == "DATE_START" ? range.setStart(value) :
          range.setEnd(value)))
      {
        reportError(i + 1, "Bad date", lines[i]);
        ok = false;
      }
    }
    else if (tag == "STAGE")
      stageName = value;
    else
      tagValues.emplace_back(tag, value);
  }

  if (ok && ! range.complete())
  {
    reportError(hbegin + 1, "Stage lacks DATE_START or DATE_END",
      lines[hbegin]);
    ok = false;
  }
  else if (ok && ! range.valid())
  {
    reportError(hbegin + 1, "Stage DATE_END is before DATE_START",
      lines[hbegin]);
    ok = false;
  }

  // Sub-headers and BBO paragraphs.  Other BBO tags are not kept yet.
  for (size_t p = 1; p < paras.size(); p++)
  {
    const auto [pbegin, pend] = paras[p];

    string_view tag, value;
    splitOnce(lines[pbegin], ' ', tag, value);

    if (SUBHEADER_TAGS.count(tag))
    {
      if (pend - pbegin != 1)
      {
        reportError(pbegin + 1, "Sub-header is not one line",
          lines[pbegin]);
        ok = false;
      }
      continue;
    }

    if (tag != "BBONO")
    {
      reportError(pbegin + 1, "Expected BBONO", lines[pbegin]);
      ok = false;
      continue;
    }

    numBBO++;

    if (! isDigits(value))
    {
      reportError(pbegin + 1, "Bad BBO number", lines[pbegin]);
      ok = false;
      continue;
    }

    unordered_set<string_view> bseen;
    for (size_t i = pbegin; i < pend; i++)
    {
      string_view btag, bvalue;
      splitOnce(lines[i], ' ', btag, bvalue);
      bseen.insert(btag);
    }

    for (const auto& btag: BBO_MANDATORY)
    {
      if (bseen.count(btag) == 0)
      {
        reportError(pbegin + 1, "BBO entry lacks " + string(btag),
          lines[pbegin]);
        ok = false;
      }
    }

    const string bbono(value);
    if (skips.count(bbono))
    {
      skipsSeen.insert(bbono);
      continue;
    }

    if (std::find(bboNumbers.begin(), bboNumbers.end(), bbono) !=
        bboNumbers.end())
    {
      reportError(pbegin + 1, "BBONO repeated in the same stage" +
        (stageName.empty() ? string("") : " " + stageName),
        lines[pbegin]);
      ok = false;
      continue;
    }

    bboNumbers.push_back(bbono);
  }

  return ok;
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


const vector<TagValue>& Stage::fields() const
{
  return tagValues;
}


const vector<string>& Stage::bbonos() const
{
  return bboNumbers;
}
