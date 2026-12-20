/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

using namespace std;

string lowerAscii(const string& s);

string upperAscii(const string& s);

string trimmed(const string& s);

string toUtf8(const filesystem::path& p);

string unquote(const string& s);

// Plausible years for bridge data.
const unsigned YEAR_MIN = 1900;
const unsigned YEAR_MAX = 2030;

// Reads a whole file into buffer.  False if it can't be read.
bool readFile(
  const string& fname,
  string& buffer);

// Splits text into lines, without the newline (and any \r before it).
void splitLines(
  const string_view text,
  vector<string_view>& lines);

// Splits at the first sep: "NAME Rikard ANDERSSON" -> "NAME" and
// "Rikard ANDERSSON".  Without a sep, all goes to head.
void splitOnce(
  const string_view s,
  const char sep,
  string_view& head,
  string_view& tail);

// True if s is non-empty and all ASCII digits.
bool isDigits(const string_view s);

// Parses all of s as an unsigned number.  False on any other character
// or overflow.
bool parseUnsigned(
  const string_view s,
  unsigned& value);

// The same, and the number must also be in [lo, hi].
bool parseUnsignedInRange(
  const string_view s,
  const unsigned lo,
  const unsigned hi,
  unsigned& value);
