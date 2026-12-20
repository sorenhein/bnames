/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;


// A counter such as ROUND or SEGMENT of a BBO file.  The forms are
//
//   3          number 3
//   3 of 10    number 3 of 10
//   2-3        numbers 2 to 3
//   2-3 of 10  numbers 2 to 3 of 10
//   4B         number 4 with a letter (A-Z or a-z)
//   last       the last one, number unknown
//
// Numbers are at least 1.  A default Counter is empty.

class Counter
{
  private:

    unsigned firstNo = 0;
    unsigned lastNo = 0;                // Same as firstNo unless a range
    unsigned totalNo = 0;               // After "of", 0 if not given
    char letter = 0;                    // 0 if none
    bool isLastFlag = false;            // "last"

  public:

    // On failure the counter is unchanged.
    bool set(const string_view s);

    bool empty() const;

    unsigned first() const;
    unsigned last() const;
    unsigned total() const;
    char suffix() const;
    bool isRange() const;
    bool isLast() const;

    // As it would be written.
    string str() const;
};
