/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;

class TagCodes;


// The membership number of a player in a national bridge organization
// (NBO), as the WBF writes it with its three-letter code of the NBO:
// NED1234.  It is split into the NBO, stored as our own
// three-letter code (NLD), and the member number ("1234").  Both are
// empty if there is no NBO number or it is a placeholder (EGY&500004).

class NBONumber
{
  private:

    string nboCode;
    string member;
    string prefixCode;                // Also for a placeholder

  public:

    // A three-letter WBF code, then the member number: upper-case
    // letters, digits and '-', with at least one digit.  Examples:
    // NED6630332, USAK076578, ITABRN123, CHI24882917-6.  The WBF code
    // must be in the "wbf" column of countries.  Leading zeros are
    // dropped from all-digit member numbers (NED0123 -> 123), but not
    // otherwise (USAK076578, IRL00M170).
    //
    // A placeholder is accepted and leaves the number empty.  On
    // failure, error says why and the number is unchanged.
    bool set(
      const string_view value,
      const TagCodes& countries,
      string& error);

    bool empty() const;

    const string& nbo() const;

    // The country of the WBF code, also for a placeholder such as
    // GER&500057 (empty if the code is not known).
    const string& prefixCountry() const;
    const string& memberNo() const;

    // "NLD 1234", or empty.
    string str() const;
};
