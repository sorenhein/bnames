/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>

using namespace std;


// The titles before a player's given names, one or more words as
// written: Dr., Prof., PD, Capt, Baron, Count, Lady, the German and
// Austrian Dr.-Ing., Mag., Hofrat, DDr., Dipl.-Ing. and other Dipl.-X
// degrees, and med. and jur. after a Dr. (Prof. Dr. med.).  Austria
// adds D.I., Ing., Dkfm., MSc., KR and others, Bangladesh Engr., Econ.
// (Economist) and Sk. (Sheikh), India military ranks such as Lt. Col.
// and Wg Cdr, and Brig. is used anywhere.  A word may be several
// titles written together (Mag.Dr., D.I.Dr.); they are kept apart.
// Some are only used in certain countries.  A default PlayerTitle is
// empty.

class PlayerTitle
{
  private:

    vector<string> words;

    bool addWord(const string_view s);

    // s as titles written together, split at dots.
    bool addJoined(const string_view s);


  public:

    // Adds a title word after the ones before.  False if s is not a
    // title word, or not one that can follow them (med. needs a Dr.);
    // the title is then unchanged.
    bool add(const string_view s);

    bool empty() const;

    // True if all the words are used in the country (a three-letter
    // code such as SWE), or if the title is empty.  Otherwise word is
    // the first one that is not.
    bool validFor(
      const string& country,
      string& word) const;

    // The words separated by spaces, or empty.
    string str() const;

    auto operator <=> (const PlayerTitle&) const = default;
};
