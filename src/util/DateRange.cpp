/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "DateRange.h"


bool DateRange::setStart(const string_view s)
{
  return first.set(s);
}


bool DateRange::setEnd(const string_view s)
{
  return last.set(s);
}


const Date& DateRange::start() const
{
  return first;
}


const Date& DateRange::end() const
{
  return last;
}


bool DateRange::complete() const
{
  return ! first.empty() && ! last.empty();
}


bool DateRange::valid() const
{
  return DateRange::complete() && first <= last;
}


void DateRange::extend(const DateRange& other)
{
  if (! other.first.empty() && (first.empty() || other.first < first))
    first = other.first;
  if (other.last > last)
    last = other.last;
}


void DateRange::fillFrom(const DateRange& other)
{
  if (first.empty())
    first = other.first;
  if (last.empty())
    last = other.last;
}


bool DateRange::overlaps(const DateRange& other) const
{
  return first <= other.last && other.first <= last;
}


string DateRange::str() const
{
  return first.str() + " to " + last.str();
}
