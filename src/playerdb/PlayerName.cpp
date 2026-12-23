/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <unordered_set>

#include "PlayerName.h"
#include "../util/Fold.h"
#include "../util/utils.h"


namespace
{
  // Single letters that are given names, not initials: U Peng LAI,
  // and the Faroese a (of) in Roi A Rogvu JOENSEN.
  const unordered_set<string_view> LETTER_NAMES =
  {
    "A", "U"
  };

  // Surname words that are particles unless they are the last one.
  // Single letters between surname words (ALMEIDA E SA) are as well.
  const unordered_set<string_view> PARTICLES =
  {
    "A", "AF", "AL", "AM", "AN", "AUF", "BEN", "BIN", "DA", "DAS", "DE",
    "DEL", "DELLA", "DEM", "DEN", "DER", "DES", "DI", "DO", "DOS", "DU",
    "E", "EL", "GENANNT", "HET", "LA", "LE", "OP", "TE", "TEN", "TER",
    "VAN", "VOM", "VON", "Y", "ZU", "ZUM", "ZUR", "'T"
  };

  // Prefixes before a capitalized surname: McKinney, MacLeod, DuPree.
  const string_view SURNAME_PREFIXES[] = {"Mac", "Mc", "Du"};

  // A particle written in lower case, as in von Klitzing: the
  // upper-case word is a particle.
  bool isLowerParticle(const string_view word)
  {
    string up;
    for (const char c: word)
    {
      if (c >= 'a' && c <= 'z')
        up += static_cast<char>(c - 'a' + 'A');
      else if (c == '\'')
        up += c;
      else
        return false;
    }
    return PARTICLES.count(up) > 0;
  }

  enum class Shape
  {
    CAPITALS,                   // ANDERSSON, D'AMICO, McCONNELL, 'T
    CAPITALIZED,                // Rikard, Jean-Paul, I-Hung
    INITIAL,                    // J.
    LETTER,                     // J, a particle or an initial lacking a dot
    BAD
  };


  // One run of letters between hyphens and apostrophes.
  bool isCapitalsSegment(const vector<CharKind>& seg)
  {
    // Mc or Mac before capitals is still a surname: McCONNELL, MacHALE.
    size_t start = 0;
    if (seg.size() >= 3 && seg[0] == CharKind::UPPER &&
        seg[1] == CharKind::LOWER)
    {
      if (seg[2] == CharKind::UPPER)
        start = 2;
      else if (seg.size() >= 4 && seg[2] == CharKind::LOWER &&
          seg[3] == CharKind::UPPER)
        start = 3;
    }

    for (size_t i = start; i < seg.size(); i++)
      if (seg[i] != CharKind::UPPER)
        return false;
    return true;
  }


  // Upper then lower (Jean), or only lower after a hyphen (Jan-e-Alam),
  // or a single capital when there are several segments (I-Hung).
  bool isCapitalizedSegment(
    const vector<CharKind>& seg,
    const bool first,
    const bool several)
  {
    size_t i = 0;
    if (seg[0] == CharKind::UPPER)
    {
      if (seg.size() == 1)
        return several;
      i = 1;
    }
    else if (first)
      return false;

    for ( ; i < seg.size(); i++)
      if (seg[i] != CharKind::LOWER)
        return false;
    return true;
  }


  Shape wordShape(
    const string_view word,
    string& error)
  {
    u32string cps;
    if (! decodeText(word, cps))
    {
      error = "Not UTF-8";
      return Shape::BAD;
    }

    if (cps.size() == 2 && cps[1] == '.')
    {
      CharInfo info;
      if (charInfo(cps[0], info) && info.kind == CharKind::UPPER)
        return Shape::INITIAL;
    }

    // Split into segments at hyphens and apostrophes.
    vector<vector<CharKind>> segs(1);
    vector<char32_t> seps;
    for (const char32_t cp: cps)
    {
      if (cp == '-' || cp == '\'')
      {
        segs.emplace_back();
        seps.push_back(cp);
        continue;
      }

      CharInfo info;
      if (! charInfo(cp, info))
      {
        error = "Unknown character " + codePointStr(cp);
        return Shape::BAD;
      }
      if (info.kind != CharKind::UPPER && info.kind != CharKind::LOWER)
        return Shape::BAD;
      segs.back().push_back(info.kind);
    }

    if (segs.size() == 1 && segs[0].size() == 1 &&
        segs[0][0] == CharKind::UPPER)
      return Shape::LETTER;

    // Only 'T may start with a separator; none may end a word or
    // follow another.
    for (size_t i = 0; i < segs.size(); i++)
    {
      if (segs[i].empty() && ! (i == 0 && seps[0] == '\''))
        return Shape::BAD;
    }

    bool caps = true;
    for (const auto& seg: segs)
      if (! seg.empty() && ! isCapitalsSegment(seg))
        caps = false;
    if (caps)
      return Shape::CAPITALS;

    if (segs[0].empty())
      return Shape::BAD;

    const bool several = (segs.size() > 1);
    for (size_t i = 0; i < segs.size(); i++)
      if (! isCapitalizedSegment(segs[i], i == 0, several))
        return Shape::BAD;
    return Shape::CAPITALIZED;
  }


  string quoted(const string_view word)
  {
    return "'" + string(word) + "'";
  }


  bool makePart(
    const string_view word,
    const NameRole role,
    NamePart& part,
    string& error)
  {
    part.text = string(word);
    part.role = role;
    if (! foldKey(word, part.key) || part.key.empty())
    {
      error = "Cannot fold " + quoted(word);
      return false;
    }
    return true;
  }


  // Splits s into words and bracket groups, e.g. "James (Jim) SMITH (2)"
  // gives words "James", "SMITH" and groups "Jim", "2", noting whether
  // the last group ended the name.
  bool splitName(
    const string_view s,
    vector<string_view>& words,
    vector<string_view>& groups,
    bool& groupLast,
    string& error)
  {
    vector<string_view> tokens;
    splitWords(s, tokens);

    groupLast = false;
    size_t i = 0;
    while (i < tokens.size())
    {
      if (tokens[i].front() != '(')
      {
        words.push_back(tokens[i]);
        groupLast = false;
        i++;
        continue;
      }

      // The group runs to the token that ends with ')'.
      size_t j = i;
      while (j < tokens.size() && tokens[j].back() != ')')
        j++;
      if (j == tokens.size())
      {
        error = "Unclosed bracket";
        return false;
      }

      const char * first = tokens[i].data() + 1;
      const char * last = tokens[j].data() + tokens[j].size() - 1;
      if (last <= first)
      {
        error = "Empty brackets";
        return false;
      }
      groups.emplace_back(first, static_cast<size_t>(last - first));
      groupLast = true;
      i = j + 1;
    }
    return true;
  }
}


bool PlayerName::parse(
  const string_view s,
  string& error)
{
  *this = PlayerName();

  if (s.empty())
  {
    error = "Empty name";
    return false;
  }
  if (s.front() == ' ' || s.back() == ' ' ||
      s.find("  ") != string_view::npos)
  {
    error = "Extra space";
    return false;
  }

  PlayerName pn;
  pn.text = string(s);

  vector<string_view> words, groups;
  bool groupLast;
  if (! splitName(s, words, groups, groupLast, error))
    return false;

  // (n) only at the very end.  Other groups are alternative names.
  for (size_t g = 0; g < groups.size(); g++)
  {
    if (! isDigits(groups[g]))
    {
      vector<string_view> altWords;
      splitWords(groups[g], altWords);
      for (const auto& w: altWords)
      {
        string err;
        const Shape shape = wordShape(w, err);
        const NameRole role = (shape == Shape::CAPITALS ? NameRole::SURNAME :
          shape == Shape::INITIAL ? NameRole::INITIAL : NameRole::GIVEN);

        NamePart part;
        if (! makePart(w, role, part, error))
          return false;
        pn.alternatives.push_back(move(part));
      }
    }
    else if (g + 1 != groups.size() || ! groupLast ||
        ! parseUnsignedInRange(groups[g], 1, 99, pn.homonym))
    {
      error = "(n) not at the end";
      return false;
    }
  }

  // Dynast after the surname, title before the given names.
  PlayerDynast dynast;
  if (words.size() >= 2 && dynast.set(words.back()))
  {
    string err;
    if (wordShape(words[words.size() - 2], err) == Shape::CAPITALS)
    {
      pn.dynast = dynast;
      words.pop_back();
    }
  }

  // Title words before the given names, leaving at least one word.
  size_t t = 0;
  while (t + 1 < words.size() && pn.title.add(words[t]))
    t++;
  words.erase(words.begin(), words.begin() + static_cast<long>(t));

  vector<Shape> shapes(words.size());
  for (size_t i = 0; i < words.size(); i++)
  {
    if (words[i] == "-")
      continue;

    string err;
    shapes[i] = wordShape(words[i], err);
    if (shapes[i] == Shape::BAD)
    {
      error = (err.empty() ? "Bad word " + quoted(words[i]) :
        err + " in " + quoted(words[i]));
      return false;
    }
  }

  // The surname is the last run of words in capitals, with single
  // letters inside it.
  size_t j = words.size();
  while (j > 0)
  {
    if (words[j-1] != "-" && shapes[j-1] == Shape::CAPITALS)
      j--;
    else if (shapes[j-1] == Shape::LETTER && j < words.size() &&
        j >= 2 && words[j-2] != "-" && shapes[j-2] == Shape::CAPITALS)
      j--;
    else
      break;
  }

  if (j == words.size())
  {
    error = "No surname in capitals at the end";
    return false;
  }

  // The given names: "-" alone, or capitalized words and initials.
  if (j == 0)
  {
    error = "No given name (use '- SURNAME' if unknown)";
    return false;
  }

  if (! (j == 1 && words[0] == "-"))
  {
    for (size_t i = 0; i < j; i++)
    {
      NameRole role;
      if (words[i] == "-")
      {
        error = "'-' not alone before the surname";
        return false;
      }
      else if (shapes[i] == Shape::CAPITALIZED ||
          (shapes[i] == Shape::LETTER && LETTER_NAMES.count(words[i])))
        role = NameRole::GIVEN;
      else if (shapes[i] == Shape::INITIAL)
        role = NameRole::INITIAL;
      else if (shapes[i] == Shape::LETTER)
      {
        error = "Initial without a dot " + quoted(words[i]);
        return false;
      }
      else
      {
        error = "Capitals before the given names end " + quoted(words[i]);
        return false;
      }

      NamePart part;
      if (! makePart(words[i], role, part, error))
        return false;
      pn.parts.push_back(move(part));
    }
  }

  for (size_t i = j; i < words.size(); i++)
  {
    const bool particle = (i + 1 < words.size() &&
      (shapes[i] == Shape::LETTER || PARTICLES.count(words[i])));

    NamePart part;
    if (! makePart(words[i],
        particle ? NameRole::PARTICLE : NameRole::SURNAME, part, error))
      return false;
    pn.parts.push_back(move(part));
  }

  *this = move(pn);
  return true;
}


bool PlayerName::parseSplit(
  const string_view given,
  const string_view surname,
  const string_view title,
  string& error)
{
  *this = PlayerName();

  for (const string_view s: {given, surname, title})
  {
    if (! s.empty() && (s.front() == ' ' || s.back() == ' ' ||
        s.find("  ") != string_view::npos))
    {
      error = "Extra space";
      return false;
    }
  }

  PlayerName pn;
  pn.text = string(title) + (title.empty() ? "" : " ") + string(given) +
    (given.empty() ? "" : " ") + string(surname);

  vector<string_view> twords;
  splitWords(title, twords);
  for (const auto& w: twords)
  {
    if (! pn.title.add(w))
    {
      error = "Bad title word " + quoted(w);
      return false;
    }
  }

  vector<string_view> gwords, groups;
  bool groupLast;
  if (! splitName(given, gwords, groups, groupLast, error))
    return false;

  for (const auto& g: groups)
  {
    vector<string_view> altWords;
    splitWords(g, altWords);
    for (const auto& w: altWords)
    {
      string err;
      const Shape shape = wordShape(w, err);
      NamePart part;
      if (! makePart(w, shape == Shape::INITIAL ? NameRole::INITIAL :
          NameRole::GIVEN, part, error))
        return false;
      pn.alternatives.push_back(move(part));
    }
  }

  // Titles first, particles last (Dr. Antje-Elisabeth von).
  size_t t = 0;
  while (t < gwords.size() && pn.title.add(gwords[t]))
    t++;
  gwords.erase(gwords.begin(), gwords.begin() + static_cast<long>(t));

  vector<string_view> swords;
  size_t p = gwords.size();
  while (p > 0 && isLowerParticle(gwords[p-1]))
    p--;
  swords.assign(gwords.begin() + static_cast<long>(p), gwords.end());
  gwords.resize(p);

  vector<string_view> rest;
  splitWords(surname, rest);
  swords.insert(swords.end(), rest.begin(), rest.end());

  if (swords.size() >= 2 && pn.dynast.set(swords.back()))
    swords.pop_back();

  if (gwords.empty() || (gwords.size() == 1 && gwords[0] == "-"))
  {
    if (gwords.empty())
    {
      error = "No given name";
      return false;
    }
  }
  else
  {
    for (const auto& w: gwords)
    {
      string err;
      const Shape shape = wordShape(w, err);
      NameRole role;
      if (shape == Shape::CAPITALIZED ||
          (shape == Shape::LETTER && LETTER_NAMES.count(w)))
        role = NameRole::GIVEN;
      else if (shape == Shape::INITIAL)
        role = NameRole::INITIAL;
      else
      {
        error = (! err.empty() ? err + " in " + quoted(w) :
          shape == Shape::LETTER ? "Initial without a dot " + quoted(w) :
          shape == Shape::CAPITALS ? "Given name in capitals " + quoted(w) :
          "Bad given name " + quoted(w));
        return false;
      }

      NamePart part;
      if (! makePart(w, role, part, error))
        return false;
      pn.parts.push_back(move(part));
    }
  }

  if (swords.empty())
  {
    error = "No surname";
    return false;
  }

  for (size_t i = 0; i < swords.size(); i++)
  {
    const string_view w = swords[i];
    const bool last = (i + 1 == swords.size());
    string err;
    const Shape shape = (isLowerParticle(w) ? Shape::LETTER :
      wordShape(w, err));

    bool prefixed = false;
    for (const auto& pre: SURNAME_PREFIXES)
    {
      string e;
      if (w.size() > pre.size() + 1 && w.substr(0, pre.size()) == pre &&
          wordShape(w.substr(pre.size()), e) == Shape::CAPITALIZED)
        prefixed = true;
    }

    bool particle;
    if (isLowerParticle(w) || (shape == Shape::CAPITALS &&
        PARTICLES.count(w)))
      particle = true;
    else if (shape == Shape::CAPITALIZED || shape == Shape::CAPITALS ||
        prefixed)
      particle = false;
    else
    {
      error = (err.empty() ? "Bad surname word " + quoted(w) :
        err + " in " + quoted(w));
      return false;
    }

    if (particle && last)
    {
      error = "Surname ends on a particle " + quoted(w);
      return false;
    }

    NamePart part;
    if (! makePart(w, particle ? NameRole::PARTICLE : NameRole::SURNAME,
        part, error))
      return false;
    pn.parts.push_back(move(part));
  }

  *this = move(pn);
  return true;
}


const string& PlayerName::str() const
{
  return text;
}


const vector<NamePart>& PlayerName::getParts() const
{
  return parts;
}


const vector<NamePart>& PlayerName::getAlternatives() const
{
  return alternatives;
}


const PlayerTitle& PlayerName::getTitle() const
{
  return title;
}


const PlayerDynast& PlayerName::getDynast() const
{
  return dynast;
}


unsigned PlayerName::getHomonym() const
{
  return homonym;
}


bool PlayerName::givenUnknown() const
{
  for (const auto& part: parts)
    if (part.role == NameRole::GIVEN || part.role == NameRole::INITIAL)
      return false;
  return true;
}


string PlayerName::surnameKey(const bool withParticles) const
{
  string key;
  for (const auto& part: parts)
  {
    if (part.role == NameRole::SURNAME ||
        (withParticles && part.role == NameRole::PARTICLE))
      key += part.key;
  }
  return key;
}
