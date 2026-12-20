/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <unordered_set>
#include <utility>

#include "FileErrors.h"

using namespace std;


// A line "TAG value", e.g. "DATE_START 1995-10-08".

struct TagLine
{
  string_view tag;
  string_view value;                  // The rest after the first space
  size_t lineNo;
  string_view text;                   // The whole line, for messages
};


// A tag and its value as kept, e.g. {"MOVEMENT", "Swiss"}.
using TagValue = pair<string, string>;


// What a block of tag lines may contain.

struct TagRules
{
  // For messages: "Unknown stage tag", "Stage lacks DATE_START".
  string what;

  // The tags allowed.  If empty, any tag is allowed and may repeat.
  unordered_set<string_view> known;

  // Tags that may appear more than once.
  unordered_set<string_view> repeatable;

  // Tags that must appear.
  vector<string_view> mandatory;
};


// Splits lines [begin, end) into tags and values.  lines[begin] has
// number firstLineNo.  Unknown and repeated tags are reported and left
// out, and so is a missing mandatory tag.  False if anything was
// reported.

bool readTags(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  const size_t firstLineNo,
  const TagRules& rules,
  FileErrors& errors,
  vector<TagLine>& tagLines);


// Sets field from the value of a tag line with field.set(value, args...),
// and reports msg (e.g. "Unknown FORM") if that fails.  False then.

template <typename T, typename... Args>
bool setOrReport(
  T& field,
  const TagLine& tl,
  FileErrors& errors,
  const string& msg,
  Args&&... args)
{
  if (field.set(tl.value, forward<Args>(args)...))
    return true;

  errors.report(tl.lineNo, msg, tl.text);
  return false;
}
