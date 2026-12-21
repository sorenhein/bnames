/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "TournamentYear.h"
#include "../util/utils.h"


bool TournamentYear::set(const string_view s)
{
  unsigned y;

  // A season, exactly as str() writes it.
  if (s.size() > 5 && s[4] == '-')
  {
    TournamentYear season;
    if (! parseYear(s.substr(0, 4), y) || ! season.setSpan(y, y + 1) ||
        season.str() != s)
      return false;

    *this = season;
    return true;
  }

  if (s.size() == 4 && parseYear(s, y))
    letter = 0;
  else if (s.size() == 5 && s[4] >= 'A' && s[4] <= 'Z' &&
      parseYear(s.substr(0, 4), y))
    letter = s[4];
  else
    return false;

  firstYear = y;
  lastYear = y;
  return true;
}


bool TournamentYear::setSpan(
  const unsigned first,
  const unsigned last)
{
  if (first < YEAR_MIN || last > YEAR_MAX ||
      (last != first && last != first + 1))
    return false;

  firstYear = first;
  lastYear = last;
  letter = 0;
  return true;
}


void TournamentYear::setLetter(const char c)
{
  letter = c;
}


bool TournamentYear::empty() const
{
  return firstYear == 0;
}


bool TournamentYear::hasLetter() const
{
  return letter != 0;
}


unsigned TournamentYear::first() const
{
  return firstYear;
}


unsigned TournamentYear::last() const
{
  return lastYear;
}


string TournamentYear::str() const
{
  if (TournamentYear::empty())
    return "";

  string s = to_string(firstYear);
  if (lastYear != firstYear)
  {
    // 2012-13, but 1999-2000.
    const string ls = to_string(lastYear);
    s += "-" + (firstYear / 100 == lastYear / 100 ? ls.substr(2) : ls);
  }

  if (letter)
    s += letter;
  return s;
}
