/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <emmintrin.h>
#include <sstream>

#include "PlayerIndex.h"
#include "GivenAlias.h"
#include "../playerdb/PlayerDB.h"
#include "../util/Fold.h"
#include "../util/utils.h"


void LetterCounts::set(const string& key)
{
  fill(begin(counts), end(counts), 0);
  for (const char c: key)
  {
    size_t b;
    if (c >= 'a' && c <= 'z')
      b = static_cast<size_t>(c - 'a');
    else if (c >= '0' && c <= '9')
      b = 26;
    else
      b = 27;
    if (counts[b] < 255)
      counts[b]++;
  }
}


unsigned letterDifference(
  const LetterCounts& a,
  const LetterCounts& b)
{
  const __m128i* pa = reinterpret_cast<const __m128i*>(a.counts);
  const __m128i* pb = reinterpret_cast<const __m128i*>(b.counts);

  // Each SAD gives two 64-bit lanes of summed absolute differences.
  const __m128i sum = _mm_add_epi64(
    _mm_sad_epu8(_mm_load_si128(pa), _mm_load_si128(pb)),
    _mm_sad_epu8(_mm_load_si128(pa + 1), _mm_load_si128(pb + 1)));

  return static_cast<unsigned>(_mm_cvtsi128_si32(sum) +
    _mm_cvtsi128_si32(_mm_srli_si128(sum, 8)));
}


void PlayerIndex::addKey(
  vector<KeyEntry>& entries,
  unordered_map<string, uint32_t>& lookup,
  const string& key,
  const Id id)
{
  if (key.empty())
    return;

  auto [it, inserted] = lookup.emplace(key,
    static_cast<uint32_t>(entries.size()));
  if (inserted)
  {
    entries.emplace_back();
    entries.back().key = key;
    entries.back().counts.set(key);
  }

  // A player's keys are added together, so a repeat is the last one.
  auto& list = entries[it->second].players;
  if (list.empty() || list.back() != id)
    list.push_back(id);
}


const PlayerIndex::KeyEntry * PlayerIndex::find(
  const vector<KeyEntry>& entries,
  const unordered_map<string, uint32_t>& lookup,
  const string& key)
{
  const auto it = lookup.find(key);
  return it == lookup.end() ? nullptr : &entries[it->second];
}


void PlayerIndex::build(const PlayerDB& playerDB)
{
  players.clear();
  surnames.clear();
  givens.clear();
  surnameLookup.clear();
  givenLookup.clear();
  countries.clear();

  for (const auto& [ebl, player]: playerDB.list())
    players.push_back(&player);
  sort(players.begin(), players.end(),
    [](const Player * a, const Player * b) { return a->ebl() < b->ebl(); });

  // The keys of the pieces of a hyphenated word.
  auto pieceKeys = [](const string& text, vector<string>& keys)
  {
    keys.clear();
    if (text.find('-') == string::npos)
      return;
    vector<string> pieces;
    splitTrimmed(text, "-", pieces);
    for (const auto& piece: pieces)
    {
      string key;
      foldKey(piece, key);
      if (! key.empty())
        keys.push_back(key);
    }
  };

  vector<string> pieces;
  for (Id id = 0; id < players.size(); id++)
  {
    const Player& p = *players[id];
    const PlayerName& name = p.name();

    addKey(surnames, surnameLookup, name.surnameKey(true), id);
    addKey(surnames, surnameLookup, name.surnameKey(false), id);

    for (const auto& part: name.getParts())
    {
      if (part.role == NameRole::SURNAME)
      {
        addKey(surnames, surnameLookup, part.key, id);
        pieceKeys(part.text, pieces);
        for (const auto& k: pieces)
          addKey(surnames, surnameLookup, k, id);
      }
      else if (part.role == NameRole::GIVEN)
      {
        addKey(givens, givenLookup, givenAliasKey(part.key), id);
        pieceKeys(part.text, pieces);
        for (const auto& k: pieces)
          addKey(givens, givenLookup, givenAliasKey(k), id);
      }
    }

    for (const auto& part: name.getAlternatives())
      if (part.role == NameRole::GIVEN)
        addKey(givens, givenLookup, givenAliasKey(part.key), id);

    countries[p.country()].push_back(id);
    for (const auto& c: p.countriesOld())
    {
      auto& list = countries[c];
      if (list.empty() || list.back() != id)
        list.push_back(id);
    }
  }
}


size_t PlayerIndex::size() const
{
  return players.size();
}


const Player& PlayerIndex::player(const Id id) const
{
  return *players[id];
}


const PlayerIndex::KeyEntry * PlayerIndex::surname(const string& key) const
{
  return find(surnames, surnameLookup, key);
}


const PlayerIndex::KeyEntry * PlayerIndex::given(const string& key) const
{
  return find(givens, givenLookup, givenAliasKey(key));
}


const vector<PlayerIndex::KeyEntry>& PlayerIndex::surnameKeys() const
{
  return surnames;
}


const vector<PlayerIndex::KeyEntry>& PlayerIndex::givenKeys() const
{
  return givens;
}


const vector<PlayerIndex::Id> * PlayerIndex::country(
  const string& code) const
{
  const auto it = countries.find(code);
  return it == countries.end() ? nullptr : &it->second;
}


string PlayerIndex::summary() const
{
  auto stats = [](const vector<KeyEntry>& entries, const string& what)
  {
    size_t total = 0;
    const KeyEntry * largest = nullptr;
    for (const auto& e: entries)
    {
      total += e.players.size();
      if (! largest || e.players.size() > largest->players.size())
        largest = &e;
    }

    ostringstream ss;
    ss << what << " keys " << entries.size() << ", entries " << total;
    if (largest)
      ss << ", largest '" << largest->key << "' with " <<
        largest->players.size();
    return ss.str() + "\n";
  };

  size_t largestCountry = 0;
  string largestCode;
  for (const auto& [code, list]: countries)
    if (list.size() > largestCountry)
    {
      largestCountry = list.size();
      largestCode = code;
    }

  ostringstream ss;
  ss << stats(surnames, "Surname") << stats(givens, "Given-name") <<
    "Countries " << countries.size() << ", largest " << largestCode <<
    " with " << largestCountry << "\n";
  return ss.str();
}
