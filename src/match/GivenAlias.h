/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>

using namespace std;


// Given names that are the same name: Rumen and Roumen, the spellings
// of Muhammad, and so on.  All work on folded keys.

// One key for all names of an alias group: the group's first name, or
// "muhammad" for the spellings of Muhammad.  Otherwise the key itself.
string givenAliasKey(const string& key);

// The same given name, or two names of one alias group.
bool sameGiven(
  const string& a,
  const string& b);

// A spelling of Muhammad: Mohamed, Mohammed, Muhammad...
bool isMuhammad(const string& key);
