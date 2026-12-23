/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "PlayerTitle.h"


namespace
{
  struct TitleInfo
  {
    string_view text;

    // The countries that use it, or empty for all.
    vector<string_view> countries;

    // Only after a doctor's title (Dr. med.).
    bool afterDoctor = false;
  };

  const TitleInfo TITLES[] =
  {
    {"Dr.", {}, false},
    {"Prof.", {}, false},
    {"PD", {"DEU", "AUT", "CHE"}, false},          // Privatdozent
    {"Dr.-Ing.", {"DEU", "AUT", "CHE"}, false},
    {"med.", {"DEU", "AUT", "CHE"}, true},
    {"jur.", {"DEU", "AUT", "CHE"}, true},
    {"Mag.", {"DEU", "AUT"}, false},                // Magister
    {"Hofrat", {"DEU", "AUT"}, false},
    {"Capt", {}, false},
    {"Baron", {"CAN", "DEU", "FRA"}, false},
    {"Count", {"SWE"}, false},
    {"Lady", {"GBR"}, false}
  };

  // Dipl.-Ing., Dipl.-Kfm., Dipl.-Biologin: Dipl.- and a word.
  const string_view DIPLOMA = "Dipl.-";
  const vector<string_view> DIPLOMA_COUNTRIES = {"DEU", "AUT", "CHE"};

  bool isDiploma(const string_view s)
  {
    if (s.size() < DIPLOMA.size() + 2 || s.substr(0, DIPLOMA.size()) !=
        DIPLOMA)
      return false;

    const string_view rest = s.substr(DIPLOMA.size());
    if (rest[0] < 'A' || rest[0] > 'Z')
      return false;
    for (size_t i = 1; i < rest.size(); i++)
    {
      const char c = rest[i];
      if (! ((c >= 'a' && c <= 'z') || (c == '.' && i + 1 == rest.size())))
        return false;
    }
    return true;
  }

  const TitleInfo * findTitle(const string_view s)
  {
    for (const auto& t: TITLES)
      if (t.text == s)
        return &t;
    return nullptr;
  }

  bool isDoctor(const string_view s)
  {
    return s == "Dr." || s == "Dr.-Ing.";
  }
}


bool PlayerTitle::add(const string_view s)
{
  if (isDiploma(s))
  {
    words.emplace_back(s);
    return true;
  }

  const TitleInfo * t = findTitle(s);
  if (! t)
    return false;
  if (t->afterDoctor && (words.empty() || ! isDoctor(words.back())))
    return false;

  words.emplace_back(s);
  return true;
}


bool PlayerTitle::empty() const
{
  return words.empty();
}


bool PlayerTitle::validFor(
  const string& country,
  string& word) const
{
  for (const auto& w: words)
  {
    const TitleInfo * t = findTitle(w);
    const auto& list = (t ? t->countries : DIPLOMA_COUNTRIES);
    if (! list.empty() &&
        find(list.begin(), list.end(), country) == list.end())
    {
      word = w;
      return false;
    }
  }
  return true;
}


string PlayerTitle::str() const
{
  string s;
  for (const auto& w: words)
  {
    if (! s.empty())
      s += ' ';
    s += w;
  }
  return s;
}
