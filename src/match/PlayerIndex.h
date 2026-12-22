/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

class Player;
class PlayerDB;


// Letter counts of a key, one byte per letter a-z, then digits and
// anything else.  Two keys whose counts differ by d in total are at
// least (d+1)/2 edits apart, also with transpositions, so this is a
// cheap filter before the edit distance.

struct LetterCounts
{
  alignas(16) uint8_t counts[32] = {};

  void set(const string& key);
};

// The sum of the count differences (SSE2).
unsigned letterDifference(
  const LetterCounts& a,
  const LetterCounts& b);


// The players of the EBL file indexed by name parts and country, for
// finding a result name without its EBL number.  Players are numbered
// in EBL order.  The indexes are global, and country is for filtering
// and ranking.
//
// Surname keys per player: the whole surname with and without its
// particles (vandenbergh, bergh), each surname word (cabanne,
// martinez) and each piece of a hyphenated one (kulovic, probst).
// Given-name keys: each given name and alternative in brackets, and
// the pieces of hyphenated ones, through givenAliasKey (so Roumen is
// under rumen).  Initials are not indexed.

class PlayerIndex
{
  public:

    using Id = uint32_t;

    struct KeyEntry
    {
      string key;
      LetterCounts counts;
      vector<Id> players;               // Ascending, each once
    };


  private:

    vector<const Player *> players;

    vector<KeyEntry> surnames;
    vector<KeyEntry> givens;
    unordered_map<string, uint32_t> surnameLookup;   // Into surnames
    unordered_map<string, uint32_t> givenLookup;     // Into givens

    // COUNTRY and COUNTRY_DEPRECATED codes.
    unordered_map<string, vector<Id>> countries;

    static void addKey(
      vector<KeyEntry>& entries,
      unordered_map<string, uint32_t>& lookup,
      const string& key,
      const Id id);

    static const KeyEntry * find(
      const vector<KeyEntry>& entries,
      const unordered_map<string, uint32_t>& lookup,
      const string& key);


  public:

    void build(const PlayerDB& playerDB);

    size_t size() const;

    const Player& player(const Id id) const;

    // nullptr if the key is not there.  Given keys go through
    // givenAliasKey first.
    const KeyEntry * surname(const string& key) const;
    const KeyEntry * given(const string& key) const;

    // All distinct keys, for scanning by letter counts.
    const vector<KeyEntry>& surnameKeys() const;
    const vector<KeyEntry>& givenKeys() const;

    // nullptr if no player has the country (a code such as NLD).
    const vector<Id> * country(const string& code) const;

    // Sizes, one line each.
    string summary() const;
};
