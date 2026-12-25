/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "NBONumber.h"
#include "../tags/TagCodes.h"
#include "../util/utils.h"


bool NBONumber::set(
  const string_view value,
  const TagCodes& countries,
  string& error)
{
  if (value.find('&') != string_view::npos)
  {
    nboCode.clear();
    member.clear();
    prefixCode = (value.size() >= 3 ?
      countries.code("wbf", string(value.substr(0, 3))) : "");
    return true;
  }

  if (value.size() < 4)
  {
    error = "NBO number too short";
    return false;
  }

  const string_view prefix = value.substr(0, 3);
  const string_view rest = value.substr(3);

  bool hasDigit = false;
  for (const char c: rest)
  {
    if (c >= '0' && c <= '9')
      hasDigit = true;
    else if (! ((c >= 'A' && c <= 'Z') || c == '-'))
    {
      error = "Bad NBO member number";
      return false;
    }
  }

  if (! hasDigit)
  {
    error = "NBO member number has no digits";
    return false;
  }

  const string code = countries.code("wbf", string(prefix));
  if (code.empty())
  {
    error = "Unknown WBF country code";
    return false;
  }

  nboCode = code;
  prefixCode = code;

  // At least one digit is kept.
  if (isDigits(rest))
  {
    const size_t firstNonZero = rest.find_first_not_of('0');
    member = (firstNonZero == string_view::npos ?
      "0" : rest.substr(firstNonZero));
  }
  else
    member = rest;

  return true;
}


bool NBONumber::empty() const
{
  return nboCode.empty();
}


const string& NBONumber::prefixCountry() const
{
  return prefixCode;
}


const string& NBONumber::nbo() const
{
  return nboCode;
}


const string& NBONumber::memberNo() const
{
  return member;
}


string NBONumber::str() const
{
  return (NBONumber::empty() ? "" : nboCode + " " + member);
}
