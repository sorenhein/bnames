/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "NameSearch.h"
#include "NameWord.h"
#include "../util/EditDistance.h"
#include "../playerdb/Player.h"


namespace
{
  // Score weights.  A score is a sum of penalties, so 0 is a perfect
  // fit and lower is better.  The name counts most; the context
  // (country, years, gender) is weighted so that it breaks ties between
  // equal names but does not override a clearly better name, as the
  // context is often wrong (players on foreign teams, men in women's
  // events, active years in the WBF file that stop early).
  //
  // From the name, through NameMatch:
  const unsigned GRADE_COST[] = {0, 4, 8};  // Exact, compatible, fuzzy
  const unsigned PER_NOTE = 1;              // Each note, e.g. a short form
  const unsigned PER_EDIT = 2;              // Each letter edit (distance)
  const unsigned PER_INITIAL = 1;           // Given name only as initial
  const unsigned PER_MISSING = 1;           // WBF given name unmatched
  const unsigned PARTIAL_SURNAME = 1;       // Only part of the surname
  const unsigned CASE_MISMATCH = 4;         // Surname on lower-case words

  // From the dynast (Jr., Sr., II, III, IV), which compareNames lets
  // pass on either side.  A father and son often share the name, so a
  // dynast in the name should pick the one that has it:
  const unsigned DYNAST_OTHER = 4;          // Name Jr., player Sr.
  const unsigned DYNAST_MISSING = 2;        // Name Jr., player without
  const unsigned DYNAST_EXTRA = 1;          // Name without, player Jr.

  // From the place of the name:
  const unsigned OTHER_COUNTRY = 3;         // Not the team's country
  const unsigned OUTSIDE_YEARS = 1;         // Outside the active years
  const unsigned MAN_IN_WOMEN = 4;          // A man in a women's event

  // The active years (WBF_ACTIVE in the WBF file) are stretched by this
  // much either way before OUTSIDE_YEARS applies.
  const unsigned YEAR_SLACK = 3;

  // Given-name hits are only used up to this many players, after
  // narrowing to the country if there is one.
  const size_t MAX_GIVEN_ONLY = 400;


  // Candidate players, collected from posting lists and then sorted
  // by id without repeats.
  struct Candidates
  {
    vector<PlayerIndex::Id> ids;

    void add(const vector<PlayerIndex::Id>& list)
    {
      ids.insert(ids.end(), list.begin(), list.end());
    }

    void finish()
    {
      sort(ids.begin(), ids.end());
      ids.erase(unique(ids.begin(), ids.end()), ids.end());
    }
  };
}


NameSearch::NameSearch(const PlayerIndex& playerIndex):
  index(playerIndex)
{
}


unsigned NameSearch::score(
  const SearchQuery& query,
  const PlayerDynast& queryDynast,
  const Player& player,
  const NameMatch& match) const
{
  unsigned s = GRADE_COST[static_cast<size_t>(match.grade)] +
    PER_NOTE * static_cast<unsigned>(match.notes.size()) +
    PER_EDIT * match.distance +
    PER_INITIAL * match.initials +
    PER_MISSING * match.missing +
    (match.partialSurname ? PARTIAL_SURNAME : 0) +
    (match.caseMismatch ? CASE_MISMATCH : 0);

  const PlayerDynast& dynast = player.name().getDynast();
  if (queryDynast.empty())
  {
    if (! dynast.empty())
      s += DYNAST_EXTRA;
  }
  else if (dynast.empty())
    s += DYNAST_MISSING;
  else if (dynast != queryDynast)
    s += DYNAST_OTHER;

  if (! query.country.empty() && player.country() != query.country)
  {
    const auto& old = player.countriesOld();
    if (std::find(old.begin(), old.end(), query.country) == old.end())
      s += OTHER_COUNTRY;
  }

  const PlayerYears& years = player.years();
  if (query.year && years.playedFrom() &&
      (query.year + YEAR_SLACK < years.playedFrom() ||
       query.year > years.playedTo() + YEAR_SLACK))
    s += OUTSIDE_YEARS;

  if (query.women && player.gender().isMale())
    s += MAN_IN_WOMEN;

  return s;
}


// What one search knows as it goes along.
struct NameSearch::State
{
  const SearchQuery& query;
  vector<NameWord> words;
  PlayerDynast dynast;                // The last one in the name, if any
  vector<string> keys;                // To look up
  vector<PlayerIndex::Id> graded;     // Sorted
  SearchResult result;

  explicit State(const SearchQuery& q): query(q) {}

  bool anyExact() const
  {
    for (const auto& h: result.hits)
      if (h.match.grade == MatchGrade::EXACT && ! h.match.caseMismatch)
        return true;
    return false;
  }
};


void NameSearch::grade(
  State& st,
  const vector<PlayerIndex::Id>& ids) const
{
  // Only the candidates not graded before.
  for (const auto id: ids)
  {
    if (binary_search(st.graded.begin(), st.graded.end(), id))
      continue;
    st.result.numCandidates++;

    const Player& player = index.player(id);

    // A player known to be dead by then (DEATH_EXACT, DECEASED) does
    // not play.
    const unsigned died = player.years().deathLatest();
    if (st.query.year != 0 && died != 0 && st.query.year > died)
      continue;

    NameMatch match = compareNames(player.name(), st.query.name);
    if (match.grade == MatchGrade::MISMATCH)
      continue;

    const unsigned s = NameSearch::score(st.query, st.dynast, player,
      match);
    st.result.hits.push_back({id, move(match), s});
  }
  st.graded.insert(st.graded.end(), ids.begin(), ids.end());
  sort(st.graded.begin(), st.graded.end());
}


void NameSearch::exactSurnames(State& st) const
{
  Candidates cands;
  for (const auto& key: st.keys)
    if (const auto * e = index.surname(key))
      cands.add(e->players);
  cands.finish();
  NameSearch::grade(st, cands.ids);
}


void NameSearch::closeSurnames(State& st) const
{
  // The words in capitals if the name has some and others, otherwise
  // all of them.
  bool anyCaps = false, anyLower = false;
  for (const auto& w: st.words)
    (w.caps ? anyCaps : anyLower) = true;

  Candidates fuzzy;
  for (const auto& w: st.words)
  {
    if (anyCaps && anyLower && ! w.caps)
      continue;
    if (NameSearch::nearSurnames(w.key, fuzzy.ids))
      st.result.fuzzySurname = true;
  }
  fuzzy.finish();
  NameSearch::grade(st, fuzzy.ids);
}


void NameSearch::givenNames(State& st) const
{
  st.result.givenOnly = true;
  Candidates given;
  for (const auto& key: st.keys)
    if (const auto * e = index.given(key))
      given.add(e->players);
  given.finish();

  const string& country = st.query.country;
  if (! country.empty() && given.ids.size() > MAX_GIVEN_ONLY)
  {
    const auto * inCountry = index.country(country);
    vector<PlayerIndex::Id> narrowed;
    if (inCountry)
      set_intersection(given.ids.begin(), given.ids.end(),
        inCountry->begin(), inCountry->end(), back_inserter(narrowed));
    given.ids.swap(narrowed);
  }

  if (given.ids.size() <= MAX_GIVEN_ONLY)
    NameSearch::grade(st, given.ids);
}


void NameSearch::finish(SearchResult& result)
{
  sort(result.hits.begin(), result.hits.end(),
    [](const SearchHit& a, const SearchHit& b)
  {
    return a.score != b.score ? a.score < b.score : a.id < b.id;
  });
  if (result.hits.size() > MAX_HITS)
    result.hits.resize(MAX_HITS);

  if (result.hits.empty())
    result.outcome = SearchOutcome::NONE;
  else if (result.hits.size() == 1 ||
      result.hits[1].score >= result.hits[0].score + MARGIN)
    result.outcome = SearchOutcome::UNIQUE;
  else
    result.outcome = SearchOutcome::AMBIGUOUS;
}


SearchResult NameSearch::find(const SearchQuery& query) const
{
  State st(query);
  splitNameWords(query.name, st.words);
  if (st.words.empty())
    return st.result;

  for (const auto& w: st.words)
    st.dynast.setKey(w.key);

  // The keys to look up: each word, its hyphen pieces, and two
  // neighboring words run together.
  for (size_t i = 0; i < st.words.size(); i++)
  {
    st.keys.push_back(st.words[i].key);
    for (const auto& piece: st.words[i].pieces)
      st.keys.push_back(piece);
    if (i + 1 < st.words.size())
      st.keys.push_back(st.words[i].key + st.words[i+1].key);
  }

  NameSearch::exactSurnames(st);
  if (! st.anyExact())
    NameSearch::closeSurnames(st);
  if (st.result.hits.empty())
    NameSearch::givenNames(st);

  NameSearch::finish(st.result);
  return st.result;
}


bool NameSearch::nearSurnames(
  const string& key,
  vector<PlayerIndex::Id>& ids) const
{
  const unsigned allowed = allowedEdits(key.size());
  if (allowed == 0)
    return false;

  LetterCounts counts;
  counts.set(key);

  bool found = false;
  for (const auto& e: index.surnameKeys())
  {
    const size_t len = e.key.size();
    if (len + allowed < key.size() || len > key.size() + allowed)
      continue;
    if (letterDifference(counts, e.counts) > 2 * allowed)
      continue;
    if (allowedEdits(min(len, key.size())) == 0 ||
        editDistance(key, e.key, allowed) > allowed)
      continue;

    ids.insert(ids.end(), e.players.begin(), e.players.end());
    found = true;
  }
  return found;
}


string outcomeStr(const SearchOutcome outcome)
{
  switch (outcome)
  {
    case SearchOutcome::UNIQUE: return "unique";
    case SearchOutcome::AMBIGUOUS: return "ambiguous";
    default: return "none";
  }
}
