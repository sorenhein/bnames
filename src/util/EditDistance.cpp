/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <vector>

#include "EditDistance.h"


unsigned editDistance(
  const string_view a,
  const string_view b,
  const unsigned maxDistance)
{
  // The shorter one goes across, so the rows are short.
  const string_view s = (a.size() <= b.size() ? a : b);
  const string_view t = (a.size() <= b.size() ? b : a);
  const size_t m = s.size();
  const size_t n = t.size();

  if (n - m > maxDistance)
    return maxDistance + 1;

  // Rows i-2, i-1 and i of the table of distances between prefixes.
  vector<unsigned> before(m + 1), prev(m + 1), cur(m + 1);
  for (size_t j = 0; j <= m; j++)
    prev[j] = static_cast<unsigned>(j);

  for (size_t i = 1; i <= n; i++)
  {
    cur[0] = static_cast<unsigned>(i);
    unsigned rowMin = cur[0];

    for (size_t j = 1; j <= m; j++)
    {
      const unsigned cost = (s[j-1] == t[i-1] ? 0 : 1);
      cur[j] = min({prev[j] + 1, cur[j-1] + 1, prev[j-1] + cost});

      if (i > 1 && j > 1 && s[j-1] == t[i-2] && s[j-2] == t[i-1])
        cur[j] = min(cur[j], before[j-2] + 1);

      rowMin = min(rowMin, cur[j]);
    }

    // No later row can be smaller than this one (a swap from row i-1
    // costs at least as much as a change into row i).
    if (rowMin > maxDistance)
      return maxDistance + 1;

    swap(before, prev);
    swap(prev, cur);
  }

  return min(prev[m], maxDistance + 1);
}


unsigned allowedEdits(const size_t len)
{
  if (len <= 3)
    return 0;
  else if (len <= 6)
    return 1;
  else
    return 2;
}
