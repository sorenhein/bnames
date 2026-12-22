/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string_view>

using namespace std;


// The number of edits that turn a into b, where an edit inserts,
// deletes or changes one letter, or swaps two neighbors (ab -> ba).
// Stops early and returns maxDistance + 1 once the distance must be
// larger than maxDistance.
unsigned editDistance(
  const string_view a,
  const string_view b,
  const unsigned maxDistance);
