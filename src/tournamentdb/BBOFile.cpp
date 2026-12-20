/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "BBOFile.h"
#include "../util/FileErrors.h"
#include "../util/TagLines.h"
#include "../util/utils.h"


// "1 16" or "1 16 NS" into first, last and side.

static bool parseRange(
  const string_view s,
  unsigned& first,
  unsigned& last,
  BBOFile::Side * side)
{
  vector<string_view> words;
  splitWords(s, words);

  if (side)
  {
    *side = BBOFile::Side::BOTH;
    if (words.size() == 3)
    {
      if (words[2] == "NS")
        *side = BBOFile::Side::NS;
      else if (words[2] == "EW")
        *side = BBOFile::Side::EW;
      else
        return false;
      words.pop_back();
    }
  }

  return words.size() == 2 &&
    parseUnsigned(words[0], first) &&
    parseUnsigned(words[1], last) &&
    first >= 1 && first <= last;
}


// Strips "key " from the front of s.

static bool stripKey(
  string_view& s,
  const string_view key)
{
  if (s.substr(0, key.size()) != key ||
      s.size() == key.size() || s[key.size()] != ' ')
    return false;
  s.remove_prefix(key.size() + 1);
  return true;
}


const vector<pair<string_view, Counter BBOFile::*>> BBOFile::counterTags =
{
  {"ROUND", &BBOFile::roundNo},
  {"SEGMENT", &BBOFile::segmentNo},
  {"SESSION", &BBOFile::sessionNo},
  {"MATCH", &BBOFile::matchNo},
  {"HALF", &BBOFile::halfNo},
  {"TABLE", &BBOFile::tableNo},
  {"SET", &BBOFile::setNo},
  {"SECTION", &BBOFile::sectionNo},
  {"QUARTER", &BBOFile::quarterNo},
  {"STANZA", &BBOFile::stanzaNo}
};


bool BBOFile::parseBoards(const string_view value)
{
  // Parts separated by " | ".  The last is "333 lines".
  vector<string_view> parts;
  size_t pos = 0;
  while (true)
  {
    const size_t bar = value.find(" | ", pos);
    parts.push_back(value.substr(pos, bar - pos));
    if (bar == string_view::npos)
      break;
    pos = bar + 3;
  }

  string_view tail = parts.back();
  const string_view suffix = " lines";
  if (tail.size() <= suffix.size() ||
      tail.substr(tail.size() - suffix.size()) != suffix ||
      ! parseUnsigned(tail.substr(0, tail.size() - suffix.size()), numLines))
    return false;

  if (parts.size() == 2)
  {
    if (! parseRange(parts[0], headerFirst, headerLast, &boardSide))
      return false;
    actualFirst = headerFirst;
    actualLast = headerLast;
    return true;
  }

  if (parts.size() != 4)
    return false;

  string_view header = parts[0], actual = parts[1], counts = parts[2];
  if (! stripKey(header, "header") ||
      ! stripKey(actual, "actual") ||
      ! stripKey(counts, "counts") ||
      ! parseRange(header, headerFirst, headerLast, nullptr) ||
      ! parseRange(actual, actualFirst, actualLast, nullptr))
    return false;

  vector<string_view> words;
  splitWords(counts, words);
  if (words.empty())
    return false;

  boardCounts.clear();
  for (const auto& w: words)
  {
    unsigned n;
    if (! parseUnsigned(w, n))
      return false;
    boardCounts.push_back(n);
  }
  return true;
}


bool BBOFile::parse(
  const vector<TagLine>& tagLines,
  const SubHeaders& subHeaders,
  const Lookups& lookups,
  FileErrors& errors)
{
  const unsigned before = errors.count();
  subs = subHeaders;

  // Unlike the TEAM tags, these may only appear once.
  bool seenNumber = false, seenDate = false, seenBoards = false;

  for (const auto& tl: tagLines)
  {
    Counter * counter = nullptr;
    for (const auto& [tag, member]: counterTags)
      if (tl.tag == tag)
        counter = &(this->*member);

    if (counter)
    {
      if (! counter->empty())
        errors.report(tl.lineNo, "Repeated BBO entry tag", tl.text);
      else if (! counter->set(tl.value))
        errors.report(tl.lineNo, "Bad " + string(tl.tag), tl.text);
      continue;
    }

    bool * seen = (tl.tag == "BBONO" ? &seenNumber :
      tl.tag == "DATE_ADDED" ? &seenDate :
      tl.tag == "BOARDS" ? &seenBoards : nullptr);
    if (seen)
    {
      if (*seen)
      {
        errors.report(tl.lineNo, "Repeated BBO entry tag", tl.text);
        continue;
      }
      *seen = true;
    }

    if (tl.tag == "BBONO")
    {
      if (isDigits(tl.value))
        bbono = tl.value;
      else
        errors.report(tl.lineNo, "Bad BBO number", tl.text);
    }
    else if (tl.tag == "DATE_ADDED")
    {
      if (! added.set(tl.value))
        errors.report(tl.lineNo, "Bad date", tl.text);
    }
    else if (tl.tag == "BOARDS")
    {
      if (! BBOFile::parseBoards(tl.value))
        errors.report(tl.lineNo, "Bad BOARDS", tl.text);
    }
    else if (tl.tag.substr(0, 4) == "TEAM" && tl.tag.size() > 6 &&
        (tl.tag[4] == '1' || tl.tag[4] == '2') && tl.tag[5] == '_')
      teams[tl.tag[4] - '1'].add(tl.tag.substr(6), tl, lookups.countries,
        errors);
    else
      tagValues.emplace_back(tl.tag, tl.value);
  }

  return errors.count() == before;
}


const string& BBOFile::number() const
{
  return bbono;
}


const Date& BBOFile::dateAdded() const
{
  return added;
}


unsigned BBOFile::firstBoard() const
{
  return actualFirst;
}


unsigned BBOFile::lastBoard() const
{
  return actualLast;
}


unsigned BBOFile::headerFirstBoard() const
{
  return headerFirst;
}


unsigned BBOFile::headerLastBoard() const
{
  return headerLast;
}


BBOFile::Side BBOFile::side() const
{
  return boardSide;
}


const vector<unsigned>& BBOFile::counts() const
{
  return boardCounts;
}


unsigned BBOFile::lines() const
{
  return numLines;
}


const Counter& BBOFile::round() const
{
  return roundNo;
}


const Counter& BBOFile::segment() const
{
  return segmentNo;
}


const Counter& BBOFile::session() const
{
  return sessionNo;
}


const Counter& BBOFile::match() const
{
  return matchNo;
}


const Counter& BBOFile::half() const
{
  return halfNo;
}


const Counter& BBOFile::table() const
{
  return tableNo;
}


const Counter& BBOFile::set() const
{
  return setNo;
}


const Counter& BBOFile::section() const
{
  return sectionNo;
}


const Counter& BBOFile::quarter() const
{
  return quarterNo;
}


const Counter& BBOFile::stanza() const
{
  return stanzaNo;
}


const SubHeaders& BBOFile::subHeaders() const
{
  return subs;
}


const Team& BBOFile::team1() const
{
  return teams[0];
}


const Team& BBOFile::team2() const
{
  return teams[1];
}


const vector<TagValue>& BBOFile::fields() const
{
  return tagValues;
}
