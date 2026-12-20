/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <compare>
#include <iterator>
#include <string>
#include <string_view>

using namespace std;


// One of a fixed list of names, such as FORM Teams or Pairs.  Names
// supplies the list:
//
//   struct FormNames
//   {
//     static constexpr string_view names[] = {"Teams", "Pairs"};
//   };
//   using Form = Choice<FormNames>;
//
// Choices sort in the order of the list.  A default Choice is empty
// and sorts first.

template<class Names>
class Choice
{
  private:

    unsigned index = 0;                 // 1-based into Names::names

  public:

    // Exactly one of the names.  On failure the choice is unchanged.
    bool set(const string_view s)
    {
      for (size_t i = 0; i < size(Names::names); i++)
      {
        if (Names::names[i] == s)
        {
          index = static_cast<unsigned>(i + 1);
          return true;
        }
      }
      return false;
    }

    bool empty() const
    {
      return index == 0;
    }

    string str() const
    {
      return (index == 0 ? "" : string(Names::names[index - 1]));
    }

    auto operator <=> (const Choice&) const = default;
};
