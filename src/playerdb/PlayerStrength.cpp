/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "PlayerStrength.h"


string StrengthPoint::str() const
{
  ostringstream ss;
  ss << fixed << setprecision(2) << source << " " << measure;
  if (year)
    ss << " " << year;
  ss << " " << value;
  if (ranked)
    ss << " (" << percentile << "%, " << percentOfMax << "% of max)";
  else
    ss << " (unranked)";
  return ss.str();
}


void PlayerStrength::add(
  const string& source,
  const string& measure,
  const unsigned year,
  const double value)
{
  pointList.push_back({source, measure, year, value, false, 0., 0.});
}


const vector<StrengthPoint>& PlayerStrength::points() const
{
  return pointList;
}


StrengthPoint * PlayerStrength::find(
  const string& source,
  const string& measure,
  const unsigned year)
{
  for (auto& p: pointList)
    if (p.source == source && p.measure == measure && p.year == year)
      return &p;
  return nullptr;
}


string PlayerStrength::str() const
{
  string s;
  for (const auto& p: pointList)
  {
    if (! s.empty())
      s += "; ";
    s += p.str();
  }
  return s;
}


void rankStrengths(
  vector<PlayerStrength *>& players,
  const string& source,
  const string& measure,
  const unsigned year)
{
  vector<StrengthPoint *> list;
  for (auto * p: players)
  {
    StrengthPoint * sp = p->find(source, measure, year);
    if (! sp)
      continue;
    sp->ranked = false;
    if (sp->value > 0.)
      list.push_back(sp);
  }
  if (list.empty())
    return;

  sort(list.begin(), list.end(), [](const StrengthPoint * a,
    const StrengthPoint * b)
  {
    return a->value < b->value;
  });

  const double maxValue = list.back()->value;
  const size_t n = list.size();

  // Equal values share the middle of their ranks.
  size_t i = 0;
  while (i < n)
  {
    size_t j = i;
    while (j + 1 < n && list[j+1]->value == list[i]->value)
      j++;

    const double rank = (i + j) / 2.;
    const double pct = (n == 1 ? 100. : 100. * rank / (n - 1));
    for (size_t k = i; k <= j; k++)
    {
      list[k]->ranked = true;
      list[k]->percentile = pct;
      list[k]->percentOfMax = 100. * list[k]->value / maxValue;
    }
    i = j + 1;
  }
}
