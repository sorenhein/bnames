/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "NameWord.h"
#include "../util/Fold.h"
#include "../util/utils.h"


void makeNameWord(
  const string_view token,
  NameWord& w)
{
  w.text = string(token);
  w.key.clear();
  w.pieces.clear();
  foldKey(token, w.key);

  if (token.find('-') != string_view::npos)
  {
    vector<string> parts;
    splitTrimmed(w.text, "-", parts);
    for (const auto& p: parts)
    {
      string key;
      foldKey(p, key);
      if (! key.empty())
        w.pieces.push_back(key);
    }
    if (w.pieces.size() < 2)
      w.pieces.clear();
  }

  u32string cps;
  decodeText(token, cps);
  unsigned upper = 0, lower = 0;
  for (const char32_t cp: cps)
  {
    CharInfo info;
    if (! charInfo(cp, info))
      continue;
    if (info.kind == CharKind::UPPER)
      upper++;
    else if (info.kind == CharKind::LOWER)
      lower++;
  }
  w.caps = (upper >= 2 && lower == 0);
  w.abbrev = (! token.empty() && token.back() == '.' && w.key.size() >= 2);
}


void splitNameWords(
  const string_view name,
  vector<NameWord>& words)
{
  words.clear();
  vector<string_view> tokens;
  splitWords(name, tokens);
  for (const auto& token: tokens)
  {
    NameWord w;
    makeNameWord(token, w);
    if (! w.key.empty())
      words.push_back(move(w));
  }
}
