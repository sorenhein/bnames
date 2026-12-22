/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <regex>
#include <unordered_map>
#include <vector>

#include "GivenAlias.h"


namespace
{
  const regex MUHAMMAD("^m[ou]h+[aeo]m+[aeo]d$");

  // A match within a group is exact, with no distance.  The first
  // name of a group is its key.
  const vector<vector<string>> GIVEN_ALIASES =
  {
    {"elisabeth", "elizabeth"},
    {"alexander", "alexandre", "aleksandar", "alexandar"},
    {"nikolai", "nikolay"},
    {"agata", "agatha"},
    {"sergei", "sergey"},
    {"paolo", "paulo"},
    {"nicolas", "nicholas"},
    {"isabella", "isabelle"},
    {"pavel", "pawel"},
    {"christian", "cristian"},
    {"sasha", "sascha"},
    {"stephen", "steven"},
    {"niklas", "nicklas"},
    {"eric", "erick"},
    {"ann", "anne"},
    {"rumen", "roumen"},
    {"rosen", "rossen"},
    {"hussein", "hussain"},
    {"edoardo", "eduardo"}
  };

  const unordered_map<string, string>& groupKeys()
  {
    static const unordered_map<string, string> m = []()
    {
      unordered_map<string, string> r;
      for (const auto& group: GIVEN_ALIASES)
        for (const auto& key: group)
          r[key] = group.front();
      return r;
    }();
    return m;
  }
}


bool isMuhammad(const string& key)
{
  return regex_match(key, MUHAMMAD);
}


string givenAliasKey(const string& key)
{
  if (isMuhammad(key))
    return "muhammad";

  const auto& m = groupKeys();
  const auto it = m.find(key);
  return it == m.end() ? key : it->second;
}


bool sameGiven(
  const string& a,
  const string& b)
{
  return a == b || givenAliasKey(a) == givenAliasKey(b);
}
