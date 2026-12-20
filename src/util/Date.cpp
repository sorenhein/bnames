/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <cstdio>

#include "Date.h"
#include "utils.h"


static bool isLeap(const unsigned y)
{
  return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}


static unsigned daysInMonth(
  const unsigned y,
  const unsigned m)
{
  static const unsigned DAYS[12] =
    {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return (m == 2 && isLeap(y) ? 29 : DAYS[m-1]);
}


bool Date::set(const string_view s)
{
  if (s.size() != 10 || s[4] != '-' || s[7] != '-')
    return false;

  unsigned y, m, d;
  if (! parseYear(s.substr(0, 4), y) ||
      ! parseUnsignedInRange(s.substr(5, 2), 1, 12, m) ||
      ! parseUnsignedInRange(s.substr(8, 2), 1, daysInMonth(y, m), d))
    return false;

  yearNo = y;
  monthNo = m;
  dayNo = d;
  return true;
}


bool Date::empty() const
{
  return yearNo == 0;
}


unsigned Date::year() const
{
  return yearNo;
}


unsigned Date::month() const
{
  return monthNo;
}


unsigned Date::day() const
{
  return dayNo;
}


string Date::str() const
{
  if (Date::empty())
    return "";

  char buf[16];
  snprintf(buf, sizeof buf, "%04u-%02u-%02u", yearNo, monthNo, dayNo);
  return buf;
}
