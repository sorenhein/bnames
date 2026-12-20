/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "Counter.h"
#include "utils.h"


static bool parsePositive(
  const string_view s,
  unsigned& n)
{
  return parseUnsigned(s, n) && n >= 1;
}


bool Counter::set(const string_view s)
{
  if (s == "last")
  {
    *this = Counter();
    isLastFlag = true;
    return true;
  }

  string_view head = s;
  unsigned total = 0;

  const size_t of = s.find(" of ");
  if (of != string_view::npos)
  {
    if (! parsePositive(s.substr(of + 4), total))
      return false;
    head = s.substr(0, of);
  }

  unsigned first, last;
  char suffix = 0;

  const size_t dash = head.find('-');
  if (dash != string_view::npos)
  {
    if (! parsePositive(head.substr(0, dash), first) ||
        ! parsePositive(head.substr(dash + 1), last) ||
        first > last)
      return false;
  }
  else
  {
    const char c = (head.empty() ? 0 : head.back());
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))
    {
      suffix = c;
      head.remove_suffix(1);
    }
    if (! parsePositive(head, first))
      return false;
    last = first;
  }

  firstNo = first;
  lastNo = last;
  totalNo = total;
  letter = suffix;
  isLastFlag = false;
  return true;
}


bool Counter::empty() const
{
  return firstNo == 0 && ! isLastFlag;
}


unsigned Counter::first() const
{
  return firstNo;
}


unsigned Counter::last() const
{
  return lastNo;
}


unsigned Counter::total() const
{
  return totalNo;
}


char Counter::suffix() const
{
  return letter;
}


bool Counter::isRange() const
{
  return lastNo != firstNo;
}


bool Counter::isLast() const
{
  return isLastFlag;
}


string Counter::str() const
{
  if (isLastFlag)
    return "last";
  if (firstNo == 0)
    return "";

  string s = to_string(firstNo);
  if (lastNo != firstNo)
    s += "-" + to_string(lastNo);
  if (letter)
    s += letter;
  if (totalNo)
    s += " of " + to_string(totalNo);
  return s;
}
