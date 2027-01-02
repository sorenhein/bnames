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

  // Two letters that stand for one Cyrillic letter, as initials: Yu.
  const unordered_set<string> DIGRAPH_INITIALS =
  {
    "Ch", "Kh", "Sh", "Ts", "Ya", "Ye", "Yo", "Yu", "Zh"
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

  // Prefixes before a capitalized surname: McKinney, MacLeod, DuPree,
  // St.George.
  const string_view SURNAME_PREFIXES[] = {"Mac", "Mc", "Du", "St."};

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

    // One Cyrillic letter written as two: Yu. for Yurii.
    if (cps.size() == 3 && cps[2] == '.' &&
        DIGRAPH_INITIALS.count(string(word.substr(0, 2))))
      return Shape::INITIAL;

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


  // Splits s into words and bracket groups, e.g. "James (Jim) SMITH"
  // gives words "James", "SMITH" and the group "Jim".
  bool splitName(
    const string_view s,
    vector<string_view>& words,
    vector<string_view>& groups,
    string& error)
  {
    vector<string_view> tokens;
    splitWords(s, tokens);

    size_t i = 0;
    while (i < tokens.size())
    {
      if (tokens[i].front() != '(')
      {
        words.push_back(tokens[i]);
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
      i = j + 1;
    }
    return true;
  }

  bool hasExtraSpace(const string_view s)
  {
    return ! s.empty() && (s.front() == ' ' || s.back() == ' ' ||
      s.find("  ") != string_view::npos);
  }


  // The words of a bracket group as alternative names.  Words in
  // capitals are surnames if capsSurname, otherwise given names.
  bool addAlternatives(
    const string_view group,
    const bool capsSurname,
    vector<NamePart>& alternatives,
    string& error)
  {
    vector<string_view> words;
    splitWords(group, words);
    for (const auto& w: words)
    {
      string err;
      const Shape shape = wordShape(w, err);
      const NameRole role =
        (capsSurname && shape == Shape::CAPITALS ? NameRole::SURNAME :
         shape == Shape::INITIAL ? NameRole::INITIAL : NameRole::GIVEN);

      NamePart part;
      if (! makePart(w, role, part, error))
        return false;
      alternatives.push_back(move(part));
    }
    return true;
  }


  // Moves the title words at the front of words into title, leaving at
  // least keep words.
  void takeTitles(
    vector<string_view>& words,
    const size_t keep,
    PlayerTitle& title)
  {
    size_t t = 0;
    while (t + keep < words.size() && title.add(words[t]))
      t++;
    words.erase(words.begin(), words.begin() + static_cast<long>(t));
  }


  // The given names: "-" alone (unknown), or capitalized words, the
  // letter names and initials.  capsError names the problem of a word
  // in capitals.
  bool addGivenNames(
    const vector<string_view>& words,
    const string& capsError,
    vector<NamePart>& parts,
    string& error)
  {
    if (words.size() == 1 && words[0] == "-")
      return true;

    for (const auto& w: words)
    {
      if (w == "-")
      {
        error = "'-' not alone before the surname";
        return false;
      }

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
          shape == Shape::CAPITALS ? capsError + " " + quoted(w) :
          "Bad given name " + quoted(w));
        return false;
      }

      NamePart part;
      if (! makePart(w, role, part, error))
        return false;
      parts.push_back(move(part));
    }
    return true;
  }


  // True for McKinney, MacLeod, DuPree.
  bool isPrefixedSurname(const string_view w)
  {
    for (const auto& pre: SURNAME_PREFIXES)
    {
      string err;
      if (w.size() > pre.size() + 1 && w.substr(0, pre.size()) == pre &&
          wordShape(w.substr(pre.size()), err) == Shape::CAPITALIZED)
        return true;
    }
    return false;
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
  if (hasExtraSpace(s))
  {
    error = "Extra space";
    return false;
  }

  PlayerName pn;
  pn.text = string(s);

  vector<string_view> words, groups;
  if (! splitName(s, words, groups, error))
    return false;

  // Groups are alternative names.
  for (const auto& g: groups)
    if (! addAlternatives(g, true, pn.alternatives, error))
      return false;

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

  takeTitles(words, 1, pn.title);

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
  if (j == 0)
  {
    error = "No given name (use '- SURNAME' if unknown)";
    return false;
  }

  const vector<string_view> given(words.begin(),
    words.begin() + static_cast<long>(j));
  if (! addGivenNames(given, "Capitals before the given names end",
      pn.parts, error))
    return false;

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

  if (hasExtraSpace(given) || hasExtraSpace(surname) ||
      hasExtraSpace(title))
  {
    error = "Extra space";
    return false;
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
  if (! splitName(given, gwords, groups, error))
    return false;

  for (const auto& g: groups)
    if (! addAlternatives(g, false, pn.alternatives, error))
      return false;

  // Titles first, particles last (Dr. Antje-Elisabeth von).  A given
  // name that is also a title (Baron, Gp) stays a given name when it
  // is the only one.
  takeTitles(gwords, 1, pn.title);

  size_t p = gwords.size();
  while (p > 0 && isLowerParticle(gwords[p-1]))
    p--;
  vector<string_view> swords(gwords.begin() + static_cast<long>(p),
    gwords.end());
  gwords.resize(p);

  vector<string_view> rest;
  splitWords(surname, rest);
  swords.insert(swords.end(), rest.begin(), rest.end());

  if (swords.size() >= 2 && pn.dynast.set(swords.back()))
    swords.pop_back();

  // A list may put the dynast after the given names (Karl Jr.|Kaiser).
  if (pn.dynast.empty() && gwords.size() >= 2 &&
      pn.dynast.set(gwords.back()))
    gwords.pop_back();

  if (gwords.empty())
  {
    error = "No given name";
    return false;
  }
  if (! addGivenNames(gwords, "Given name in capitals", pn.parts, error))
    return false;

  if (swords.empty())
  {
    error = "No surname";
    return false;
  }

  for (size_t i = 0; i < swords.size(); i++)
  {
    const string_view w = swords[i];
    string err;
    const bool lower = isLowerParticle(w);
    const Shape shape = (lower ? Shape::LETTER : wordShape(w, err));

    bool particle;
    if (lower || (shape == Shape::CAPITALS && PARTICLES.count(w)))
      particle = true;
    else if (shape == Shape::CAPITALIZED || shape == Shape::CAPITALS ||
        isPrefixedSurname(w) || (w == "St." && i + 1 < swords.size()))
      particle = false;
    else
    {
      error = (err.empty() ? "Bad surname word " + quoted(w) :
        err + " in " + quoted(w));
      return false;
    }

    if (particle && i + 1 == swords.size())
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
