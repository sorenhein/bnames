/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <compare>
#include <string>
#include <string_view>

#include "Date.h"

using namespace std;


// From a start date to an end date, both inclusive.  Either may be
// empty while the range is being built.  Ranges sort by start, then end.

class DateRange
{
  private:

    Date first;
    Date last;

  public:

    // YYYY-MM-DD as for Date.  On failure the range is unchanged.
    bool setStart(const string_view s);
    bool setEnd(const string_view s);

    const Date& start() const;
    const Date& end() const;

    // Both ends are set.
    bool complete() const;

    // Both ends are set and the start is not after the end.
    bool valid() const;

    // Widens the range to cover other.  An empty end takes the other's.
    void extend(const DateRange& other);

    // Sets only the ends that are empty, from other.
    void fillFrom(const DateRange& other);

    // At least one day in common.  Both ranges must be complete.
    bool overlaps(const DateRange& other) const;

    // "2011-02-26 to 2011-03-13".
    string str() const;

    auto operator <=> (const DateRange&) const = default;
};
