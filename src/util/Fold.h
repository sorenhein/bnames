/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;


// Folding text to plain lower-case ASCII, so that names from different
// sources can be compared: "Müller" and "MUELLER" both give "mueller".
//
// Letters lose their accents (é -> e, ł -> l), and a few become two
// letters (ä -> ae, ö -> oe, ü -> ue, ß -> ss, æ -> ae).  Cyrillic
// letters that look like Latin ones (е, о, ...) are folded as Latin,
// as they turn up in Latin names by mistake.

enum class CharKind
{
  UPPER,
  LOWER,
  DIGIT,
  OTHER                         // Known, but not a letter or digit
};

struct CharInfo
{
  CharKind kind = CharKind::OTHER;
  string_view fold;             // E.g. "ue" for ü; empty for OTHER
};


// Decodes text into code points.  Text that is not valid UTF-8 is
// decoded as Windows-1252 instead, and the result is false.
bool decodeText(
  const string_view text,
  u32string& cps);

// Looks up one code point.  False if it is not known (e.g. Chinese).
bool charInfo(
  const char32_t cp,
  CharInfo& info);

// Folds text to its key: letters and digits folded, all else dropped.
// "D'AMICO" -> "damico".  False if text is not valid UTF-8 or has a
// character that is not known; the key then has the rest.
bool foldKey(
  const string_view text,
  string& key);

// "U+00E9" for messages.
string codePointStr(const char32_t cp);
