/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "TagLines.h"
#include "FileErrors.h"
#include "utils.h"


static string capitalized(const string& s)
{
  string t = s;
  if (! t.empty() && t[0] >= 'a' && t[0] <= 'z')
    t[0] = static_cast<char>(t[0] - 'a' + 'A');
  return t;
}


bool readTags(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  const size_t firstLineNo,
  const TagRules& rules,
  FileErrors& errors,
  vector<TagLine>& tagLines)
{
  const unsigned before = errors.count();
  tagLines.clear();

  // The distinct tags so far.  Blocks have few, so a vector is faster
  // than a set.
  vector<string_view> seen;
  auto isSeen = [&seen](const string_view tag)
  {
    return find(seen.begin(), seen.end(), tag) != seen.end();
  };

  for (size_t i = begin; i < end; i++)
  {
    TagLine tl;
    tl.lineNo = firstLineNo + (i - begin);
    tl.text = lines[i];
    splitOnce(tl.text, ' ', tl.tag, tl.value);

    if (! rules.known.empty())
    {
      if (rules.known.count(tl.tag) == 0)
      {
        errors.report(tl.lineNo, "Unknown " + rules.what + " tag", tl.text);
        continue;
      }

      if (rules.repeatable.count(tl.tag) == 0 && isSeen(tl.tag))
      {
        errors.report(tl.lineNo, "Repeated " + rules.what + " tag",
          tl.text);
        continue;
      }
    }
    if (! isSeen(tl.tag))
      seen.push_back(tl.tag);

    tagLines.push_back(tl);
  }

  for (const auto& tag: rules.mandatory)
  {
    if (! isSeen(tag))
      errors.report(firstLineNo, capitalized(rules.what) + " lacks " +
        string(tag), begin < end ? lines[begin] : string_view());
  }

  return errors.count() == before;
}
