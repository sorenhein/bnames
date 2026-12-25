/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <charconv>
#include <vector>

#include "WBFRanking.h"
#include "../util/utils.h"


namespace
{
  const string TAGS[NUM_RANKING_LISTS] =
  {
    "WBF_OPEN", "WBF_MIXED", "WBF_SENIOR", "WBF_WOMEN"
  };

  const vector<string> OPEN_TITLES = {"WGM", "WLM", "WIM", "WM"};
  const vector<string> SENIOR_TITLES = {"SGM", "SLM", "SIM", "SM"};


  // Digits, optionally a dot and more digits.
  bool parsePoints(
    const string_view s,
    double& value)
  {
    const size_t dot = s.find('.');
    const string_view whole = s.substr(0, dot);
    if (! isDigits(whole))
      return false;
    if (dot != string_view::npos && ! isDigits(s.substr(dot + 1)))
      return false;

    const auto [ptr, ec] = from_chars(s.data(), s.data() + s.size(), value);
    return ec == errc() && ptr == s.data() + s.size();
  }


  // YYYY-MM.
  bool parseDate(
    const string_view s,
    unsigned& year,
    unsigned& month)
  {
    if (s.size() != 7 || s[4] != '-')
      return false;
    return parseYear(s.substr(0, 4), year) &&
      parseUnsignedInRange(s.substr(5, 2), 1, 12, month);
  }
}


bool WBFRanking::set(
  const string_view value,
  const RankingList list,
  string& error)
{
  vector<string_view> fields;
  string_view rest = value;
  while (true)
  {
    string_view head, tail;
    splitOnce(rest, '|', head, tail);
    fields.push_back(head);
    if (head.size() == rest.size())
      break;
    rest = tail;
  }

  if (fields.size() != 5)
  {
    error = "Ranking needs date|rank|title|MP|PP";
    return false;
  }

  WBFRanking r;
  if (! parseDate(fields[0], r.rankYear, r.rankMonth))
  {
    error = "Bad ranking date";
    return false;
  }

  if (! parseUnsigned(fields[1], r.rankNo) || r.rankNo == 0)
  {
    error = "Bad rank";
    return false;
  }

  r.rankTitle = string(fields[2]);
  if (! r.rankTitle.empty())
  {
    const auto& titles = (list == RankingList::SENIOR ?
      SENIOR_TITLES : OPEN_TITLES);
    bool found = false;
    for (const auto& t: titles)
      if (t == r.rankTitle)
        found = true;
    if (! found)
    {
      error = "Bad title for " + rankingTag(list);
      return false;
    }
  }

  if (! parsePoints(fields[3], r.mpValue))
  {
    error = "Bad MP";
    return false;
  }
  if (! parsePoints(fields[4], r.ppValue))
  {
    error = "Bad PP";
    return false;
  }
  r.mpText = string(fields[3]);
  r.ppText = string(fields[4]);

  *this = move(r);
  return true;
}


bool WBFRanking::empty() const
{
  return rankNo == 0;
}


unsigned WBFRanking::year() const
{
  return rankYear;
}


unsigned WBFRanking::month() const
{
  return rankMonth;
}


unsigned WBFRanking::rank() const
{
  return rankNo;
}


const string& WBFRanking::title() const
{
  return rankTitle;
}


double WBFRanking::mp() const
{
  return mpValue;
}


double WBFRanking::pp() const
{
  return ppValue;
}


string WBFRanking::str() const
{
  if (WBFRanking::empty())
    return "";

  const string mm = (rankMonth < 10 ? "0" : "") + to_string(rankMonth);
  return to_string(rankYear) + "-" + mm + "|" + to_string(rankNo) + "|" +
    rankTitle + "|" + mpText + "|" + ppText;
}


const string& rankingTag(const RankingList list)
{
  return TAGS[static_cast<size_t>(list)];
}
