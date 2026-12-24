/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "WBFNumber.h"
#include "../tags/TagCodes.h"
#include "../util/utils.h"


bool WBFNumber::set(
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
    error = "WBF number too short";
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
      error = "Bad WBF member number";
      return false;
    }
  }

  if (! hasDigit)
  {
    error = "WBF member number has no digits";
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


bool WBFNumber::empty() const
{
  return nboCode.empty();
}


const string& WBFNumber::prefixCountry() const
{
  return prefixCode;
}


const string& WBFNumber::nbo() const
{
  return nboCode;
}


const string& WBFNumber::memberNo() const
{
  return member;
}


string WBFNumber::str() const
{
  return (WBFNumber::empty() ? "" : nboCode + " " + member);
}
