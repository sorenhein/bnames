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


// A word of a name as written in the results, with its comparison key.

struct NameWord
{
  string text;                // As written
  string key;                 // Folded: lower-case ASCII letters, digits
  vector<string> pieces;      // Keys of its hyphen pieces, if several
  bool caps = false;          // All letters in capitals
  bool abbrev = false;        // Ends with a dot, e.g. Md.
};


void makeNameWord(
  const string_view token,
  NameWord& w);

// The words of a name, dropping those with an empty key such as "-".
void splitNameWords(
  const string_view name,
  vector<NameWord>& words);
