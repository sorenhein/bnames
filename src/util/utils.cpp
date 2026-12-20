/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <charconv>
#include <fstream>

#include "utils.h"

namespace fs = std::filesystem;


string lowerAscii(const string& s)
{
  string t = s;
  for (char& c : t)
  {
    if (c >= 'A' && c <= 'Z')
      c = static_cast<char>(c - 'A' + 'a');
  }
  return t;
}


string upperAscii(const string& s)
{
  string t = s;
  for (char& c : t)
  {
    if (c >= 'a' && c <= 'z')
      c = static_cast<char>(c - 'a' + 'A');
  }
  return t;
}


string trimmed(const string& s)
{
  const auto b = s.find_first_not_of(" \t\r\n");
  if (b == string::npos)
    return "";
  const auto e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}


string toUtf8(const fs::path& p)
{
  const auto u = p.u8string(); // std::u8string in C++20
  return string(reinterpret_cast<const char *>(u.data()), u.size());
}


string unquote(const string& s)
{
  if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
    return s.substr(1, s.size() - 2);
  return s;
}



void splitOnce(
  const string_view s,
  const char sep,
  string_view& head,
  string_view& tail)
{
  const size_t pos = s.find(sep);
  if (pos == string_view::npos)
  {
    head = s;
    tail = string_view();
  }
  else
  {
    head = s.substr(0, pos);
    tail = s.substr(pos + 1);
  }
}


bool isDigits(const string_view s)
{
  if (s.empty())
    return false;

  for (const char c: s)
    if (c < '0' || c > '9')
      return false;
  return true;
}


bool parseUnsigned(
  const string_view s,
  unsigned& value)
{
  if (s.empty())
    return false;

  const auto [ptr, ec] = from_chars(s.data(), s.data() + s.size(), value);
  return ec == errc() && ptr == s.data() + s.size();
}


bool parseUnsignedInRange(
  const string_view s,
  const unsigned lo,
  const unsigned hi,
  unsigned& value)
{
  unsigned v;
  if (! parseUnsigned(s, v) || v < lo || v > hi)
    return false;

  value = v;
  return true;
}


bool readFile(
  const string& fname,
  string& buffer)
{
  ifstream fin(fname, ios::binary | ios::ate);
  if (! fin)
    return false;

  buffer.assign(static_cast<size_t>(fin.tellg()), '\0');
  fin.seekg(0);
  fin.read(buffer.data(), static_cast<streamsize>(buffer.size()));
  return static_cast<bool>(fin);
}


void splitLines(
  const string_view text,
  vector<string_view>& lines)
{
  lines.clear();
  size_t pos = 0;
  while (pos < text.size())
  {
    size_t end = text.find('\n', pos);
    if (end == string_view::npos)
      end = text.size();

    string_view line = text.substr(pos, end - pos);
    if (! line.empty() && line.back() == '\r')
      line.remove_suffix(1);

    lines.push_back(line);
    pos = end + 1;
  }
}


bool parseYear(
  const string_view s,
  unsigned& year)
{
  return parseUnsignedInRange(s, YEAR_MIN, YEAR_MAX, year);
}


void splitTrimmed(
  const string& s,
  const string& sep,
  vector<string>& parts,
  const size_t maxParts)
{
  parts.clear();
  size_t start = 0;
  while (parts.size() + 1 < maxParts)
  {
    const size_t pos = s.find(sep, start);
    if (pos == string::npos)
      break;
    parts.push_back(trimmed(s.substr(start, pos - start)));
    start = pos + sep.size();
  }
  parts.push_back(trimmed(s.substr(start)));
}


void splitWords(
  const string_view s,
  vector<string_view>& words)
{
  words.clear();
  size_t pos = 0;
  while (pos < s.size())
  {
    if (s[pos] == ' ' || s[pos] == '\t')
    {
      pos++;
      continue;
    }

    size_t next = pos;
    while (next < s.size() && s[next] != ' ' && s[next] != '\t')
      next++;

    words.push_back(s.substr(pos, next - pos));
    pos = next;
  }
}


bool isSeparator(
  const string_view line,
  const char c)
{
  return line.size() >= 5 && line.find_first_not_of(c) == string_view::npos;
}


void splitParagraphs(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  vector<pair<size_t, size_t>>& paras)
{
  paras.clear();
  size_t i = begin;
  while (i < end)
  {
    while (i < end && lines[i].empty())
      i++;
    if (i == end)
      break;

    const size_t start = i;
    while (i < end && ! lines[i].empty())
      i++;
    paras.emplace_back(start, i);
  }
}
