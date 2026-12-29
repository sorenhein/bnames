/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "PlayerYears.h"


namespace
{
  // The tighter of two lower bounds and of two upper bounds, 0 being
  // open.
  unsigned tighterLo(
    const unsigned a,
    const unsigned b)
  {
    return max(a, b);
  }

  unsigned tighterHi(
    const unsigned a,
    const unsigned b)
  {
    if (a == 0)
      return b;
    if (b == 0)
      return a;
    return min(a, b);
  }

  bool empty(
    const unsigned lo,
    const unsigned hi)
  {
    return lo != 0 && hi != 0 && lo > hi;
  }
}


bool PlayerYears::Range::exact() const
{
  return lo != 0 && lo == hi;
}


string PlayerYears::Range::str() const
{
  if (lo == 0 && hi == 0)
    return "-";
  if (exact())
    return to_string(lo);
  return (lo ? to_string(lo) : "") + "-" + (hi ? to_string(hi) : "");
}


bool PlayerYears::narrow(
  const Range& birth,
  const Range& death,
  string& error)
{
  Range b{tighterLo(birthRange.lo, birth.lo),
    tighterHi(birthRange.hi, birth.hi)};
  Range d{tighterLo(deathRange.lo, death.lo),
    tighterHi(deathRange.hi, death.hi)};

  // Born no later than died.
  d.lo = tighterLo(d.lo, b.lo);
  b.hi = tighterHi(b.hi, d.hi);

  if (empty(b.lo, b.hi) || empty(d.lo, d.hi))
  {
    error = "Years contradict what is known (" + PlayerYears::str() + ")";
    return false;
  }

  birthRange = b;
  deathRange = d;
  return true;
}


bool PlayerYears::setBirth(
  const unsigned year,
  string& error)
{
  return PlayerYears::narrow({year, year}, {}, error);
}


bool PlayerYears::setDeath(
  const unsigned year,
  string& error)
{
  return PlayerYears::narrow({}, {year, year}, error);
}


bool PlayerYears::setDeadBy(
  const unsigned year,
  string& error)
{
  return PlayerYears::narrow({}, {0, year}, error);
}


bool PlayerYears::addActive(
  const unsigned year,
  string& error)
{
  if (! PlayerYears::narrow({0, year}, {year, 0}, error))
    return false;

  if (activeFrom == 0 || year < activeFrom)
    activeFrom = year;
  if (year > activeTo)
    activeTo = year;
  return true;
}


bool PlayerYears::addAge(
  const unsigned year,
  const unsigned minAge,
  const unsigned maxAge,
  string& error)
{
  const unsigned lo = (maxAge == 0 || maxAge + 1 >= year ? 0 :
    year - maxAge - 1);
  const unsigned hi = (minAge >= year ? 0 : year - minAge);
  return PlayerYears::narrow({lo, hi}, {}, error);
}


unsigned PlayerYears::birthEarliest() const
{
  return birthRange.lo;
}


unsigned PlayerYears::birthLatest() const
{
  return birthRange.hi;
}


unsigned PlayerYears::deathEarliest() const
{
  return deathRange.lo;
}


unsigned PlayerYears::deathLatest() const
{
  return deathRange.hi;
}


unsigned PlayerYears::playedFrom() const
{
  return activeFrom;
}


unsigned PlayerYears::playedTo() const
{
  return activeTo;
}


unsigned PlayerYears::birth() const
{
  return birthRange.exact() ? birthRange.lo : 0;
}


unsigned PlayerYears::death() const
{
  return deathRange.exact() ? deathRange.lo : 0;
}


string PlayerYears::str() const
{
  const Range played{activeFrom, activeTo};
  return "born " + birthRange.str() + ", died " + deathRange.str() +
    ", played " + played.str();
}
