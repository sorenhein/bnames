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

class PlayerName;


// How well a name from elsewhere fits a name in the EBL file.  From
// best to worst:
//
// - EXACT: the same words, apart from case, accents and order.
// - COMPATIBLE: nothing contradicts, but something is missing or
//   shortened: an initial for a given name, a missing or extra given
//   name, a nickname, missing particles or only part of the surname.
// - FUZZY: as COMPATIBLE, but with a typo (a few edits, or ue for u).
// - MISMATCH: the surname is not there, or a given name differs.

enum class MatchGrade
{
  EXACT,
  COMPATIBLE,
  FUZZY,
  MISMATCH
};

struct NameMatch
{
  MatchGrade grade = MatchGrade::MISMATCH;
  vector<string> notes;               // E.g. "initial 'J' for 'John'"

  // Letter edits in the words that matched with typos, so far: ue for
  // u counts as one.  An exact match may have some.
  unsigned distance = 0;

  // Given names matched only by an initial: J. for John, or John for
  // J.  Fine, but not as good as the full name.
  unsigned initials = 0;

  // EBL given names that nothing matched (John for John Henry), and
  // whether only part of the surname did.  Fine, but not as good.
  unsigned missing = 0;
  bool partialSurname = false;

  // The other name has words in capitals and words not, but the
  // surname was found only on words not in capitals.  Results write the
  // surname in capitals, so MARIE Benjamin is a weaker fit for
  // Marie BENJAMIN (surname on "Benjamin") than for Benjamin MARIE.
  bool caseMismatch = false;

  string gradeStr() const;

  string notesStr() const;            // Joined with "; "
};


// The other name may have its words in any order and any case, but the
// surname must be at the start or at the end of it.
NameMatch compareNames(
  const PlayerName& ebl,
  const string_view other);

string gradeStr(const MatchGrade grade);
