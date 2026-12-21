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


// A player name as written in the EBL file, split into its parts:
//
//   [title] given-names SURNAME [suffix] [(n)]
//
// - The title is one of Dr., Baron, Count, Lady, Capt.
// - Given names are capitalized (Jean-Paul, I-Hung, Jan-e-Alam) or
//   initials with a dot (J.), or the single letter U.  "-" alone
//   means they are unknown.
//   Anything in brackets, e.g. James (Jim), is an alternative name.
// - The surname is one or more words in capitals, which may include
//   particles (VAN DEN BERGH, DE LA VEGA), single-letter ones
//   between surname words (ALMEIDA E SA), Mc and Mac (McCONNELL) and
//   apostrophes (D'AMICO, VAN 'T OEVER).
// - The suffix is one of Jr., Sr., II, III, IV.
// - (n) tells apart players of the same name.
//
// The order of the parts is kept.  Each has a key for comparing: lower
// case, plain ASCII, letters only ("D'AMICO" -> "damico").

enum class NameRole
{
  GIVEN,
  INITIAL,
  SURNAME,
  PARTICLE                      // In the surname, e.g. VAN, DE, E
};

struct NamePart
{
  string text;                  // As written, e.g. "D'AMICO" or "J."
  string key;                   // E.g. "damico" or "j"
  NameRole role = NameRole::GIVEN;
};


class PlayerName
{
  private:

    string text;                        // The whole name as written

    vector<NamePart> parts;             // Given names, then the surname
    vector<NamePart> alternatives;      // From brackets
    string title;                       // Not used for matching
    string suffix;
    unsigned homonym = 0;               // n in (n), or 0


  public:

    // False if the name does not follow the rules above, with the
    // reason in error.  On failure the name is empty.
    bool parse(
      const string_view s,
      string& error);

    const string& str() const;

    const vector<NamePart>& getParts() const;

    const vector<NamePart>& getAlternatives() const;

    const string& getTitle() const;

    const string& getSuffix() const;

    unsigned getHomonym() const;

    // True for "- SURNAME".
    bool givenUnknown() const;

    // The surname keys run together, with or without the particles:
    // VAN DEN BERGH -> "vandenbergh" or "bergh".
    string surnameKey(const bool withParticles = true) const;
};
