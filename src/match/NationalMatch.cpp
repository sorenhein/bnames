/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_set>

#include "NationalMatch.h"
#include "NameSearch.h"
#include "PlayerIndex.h"
#include "../national/NationalDB.h"
#include "../playerdb/PlayerDB.h"
#include "../util/EditDistance.h"
#include "../util/Fold.h"
#include "../util/Report.h"
#include "../util/utils.h"


namespace
{
  // A word for compareNames: ASCII as written, other letters folded
  // (ü -> ue, or u if shortUmlauts, as the WBF file writes both), the
  // rest dropped.  In capitals if caps (Müller -> MUELLER, L'Estocq ->
  // L'ESTOCQ).
  string transcribe(
    const string& text,
    const bool caps,
    const bool shortUmlauts)
  {
    u32string cps;
    decodeText(text, cps);
    string out;
    for (const char32_t cp: cps)
    {
      if (cp < 0x80)
      {
        out += static_cast<char>(caps && cp >= 'a' && cp <= 'z' ?
          cp - 'a' + 'A' : cp);
        continue;
      }

      CharInfo info;
      if (! charInfo(cp, info) || info.kind == CharKind::OTHER)
        continue;
      string f(info.fold);
      if (shortUmlauts && f.size() == 2 && f[1] == 'e')
        f.resize(1);
      if (caps)
        f = upperAscii(f);
      else if (info.kind == CharKind::UPPER && ! f.empty())
        f[0] = static_cast<char>(f[0] - 'a' + 'A');
      out += f;
    }
    return out;
  }


  // The surname keys of a name, as PlayerIndex makes them, and more.
  void surnameKeys(
    const PlayerName& name,
    vector<string>& keys)
  {
    keys.clear();
    keys.push_back(name.surnameKey(true));
    keys.push_back(name.surnameKey(false));

    for (const auto& part: name.getParts())
    {
      if (part.role != NameRole::SURNAME)
        continue;
      keys.push_back(part.key);
      if (part.text.find('-') == string::npos)
        continue;

      vector<string> pieces;
      splitTrimmed(part.text, "-", pieces);
      for (const auto& piece: pieces)
      {
        string key;
        foldKey(piece, key);
        keys.push_back(key);
      }
    }

    // The same with umlauts as one letter (Böhlke as bohlke), as the
    // WBF file often has them.
    string whole, bare;
    for (const auto& part: name.getParts())
    {
      if (part.role != NameRole::SURNAME && part.role != NameRole::PARTICLE)
        continue;
      string key;
      foldKey(transcribe(part.text, false, true), key);
      whole += key;
      if (part.role == NameRole::SURNAME)
      {
        bare += key;
        keys.push_back(key);
      }
    }
    keys.push_back(whole);
    keys.push_back(bare);

    keys.erase(remove(keys.begin(), keys.end(), ""), keys.end());
    sort(keys.begin(), keys.end());
    keys.erase(unique(keys.begin(), keys.end()), keys.end());
  }


  // The penalty of a fit, as in NameSearch: 0 is a perfect fit.
  unsigned fitScore(const NameMatch& m)
  {
    static const unsigned GRADE_COST[] = {0, 4, 8, 99};
    return GRADE_COST[static_cast<unsigned>(m.grade)] +
      2 * m.distance + m.initials + m.missing +
      (m.partialSurname ? 1 : 0) + (m.caseMismatch ? 4 : 0);
  }


  string notesStr(const NameMatch& m)
  {
    string s = m.notesStr();
    auto add = [&](const string& what, const unsigned n)
    {
      if (n)
        s += (s.empty() ? "" : "; ") + what + " " + to_string(n);
    };
    add("letter edits", m.distance);
    add("initials", m.initials);
    add("missing given names", m.missing);
    return s;
  }


  // The first strength point's value, e.g. "MPcurrent 2025 8.39".
  string strengthStr(const NationalPlayer& np)
  {
    const auto& points = np.strength().points();
    if (points.empty())
      return "";

    ostringstream ss;
    ss << points[0].measure << " " << points[0].year << " " <<
      fixed << setprecision(2) << points[0].value;
    return ss.str();
  }
}


string NationalMatch::queryName(
  const NationalPlayer& np,
  const bool shortUmlauts)
{
  string s;
  for (const auto& part: np.name().getParts())
  {
    const bool surname = (part.role == NameRole::SURNAME ||
      part.role == NameRole::PARTICLE);
    s += (s.empty() ? "" : " ") +
      transcribe(part.text, surname, shortUmlauts);
  }
  return s;
}


void NationalMatch::index()
{
  bySurname.clear();
  vector<string> keys;
  const auto& list = national->players();
  for (size_t i = 0; i < list.size(); i++)
  {
    if (list[i].name().getParts().empty())
      continue;
    surnameKeys(list[i].name(), keys);
    for (const auto& k: keys)
      bySurname[k].push_back(i);
  }
}


NameMatch NationalMatch::fitName(
  const PlayerName& name,
  const NationalPlayer& np)
{
  NameMatch match = compareNames(name, NationalMatch::queryName(np, false));
  NameMatch matchShort = compareNames(name,
    NationalMatch::queryName(np, true));
  if (fitScore(matchShort) < fitScore(match))
    match = move(matchShort);

  // The list's alternatives in brackets, as in Bernd (Bernhard), only
  // count with its name as the structured one.
  if (match.grade == MatchGrade::MISMATCH &&
      ! np.name().getAlternatives().empty())
    match = compareNames(np.name(), name.str());

  // The query leaves out the dynast.  A father and son often share the
  // name: Jr. against Sr. is another person, and a dynast on one side
  // only is not an exact fit.
  const PlayerDynast& wd = name.getDynast();
  const PlayerDynast& ld = np.name().getDynast();
  if (match.grade != MatchGrade::MISMATCH && wd != ld)
  {
    if (! wd.empty() && ! ld.empty())
      match.grade = MatchGrade::MISMATCH;
    else
    {
      if (match.grade == MatchGrade::EXACT)
        match.grade = MatchGrade::COMPATIBLE;
      match.notes.push_back("dynast '" + (wd.empty() ? ld : wd).str() +
        "' only in the " + (wd.empty() ? "list" : "WBF name"));
    }
  }
  return match;
}


void NationalMatch::findFits(Entry& entry) const
{
  const PlayerName& name = entry.player->name();
  vector<string> keys;
  surnameKeys(name, keys);

  auto grade = [&](const vector<size_t>& indices)
  {
    for (const auto i: indices)
    {
      NameMatch match = NationalMatch::fitName(name,
        national->players()[i]);
      if (match.grade != MatchGrade::MISMATCH)
        entry.fits.push_back({i, move(match)});
    }
  };

  vector<size_t> cands;
  for (const auto& k: keys)
  {
    auto it = bySurname.find(k);
    if (it != bySurname.end())
      cands.insert(cands.end(), it->second.begin(), it->second.end());
  }
  sort(cands.begin(), cands.end());
  cands.erase(unique(cands.begin(), cands.end()), cands.end());
  grade(cands);

  if (entry.fits.empty())
  {
    // Surnames a few edits away.
    vector<size_t> fuzzy;
    for (const auto& [key, indices]: bySurname)
      for (const auto& k: keys)
        if (editDistance(k, key, allowedEdits(k.size())) <=
            allowedEdits(k.size()))
        {
          fuzzy.insert(fuzzy.end(), indices.begin(), indices.end());
          break;
        }
    sort(fuzzy.begin(), fuzzy.end());
    fuzzy.erase(unique(fuzzy.begin(), fuzzy.end()), fuzzy.end());
    grade(fuzzy);
    entry.fuzzySurname = ! entry.fits.empty();
  }

  stable_sort(entry.fits.begin(), entry.fits.end(),
    [](const Fit& a, const Fit& b)
  {
    return fitScore(a.match) < fitScore(b.match);
  });

  entry.numBest = 0;
  for (const auto& f: entry.fits)
    if (fitScore(f.match) == fitScore(entry.fits[0].match))
      entry.numBest++;
}


void NationalMatch::run(
  const PlayerDB& playerDB,
  const NationalDB& nationalDB,
  const string& countryCode)
{
  country = countryCode;
  national = &nationalDB;
  wbfDB = &playerDB;
  entries.clear();
  others.clear();
  NationalMatch::index();

  for (const auto& [wbf, player]: playerDB.list())
  {
    const auto& old = player.countriesOld();
    const bool byCountry = (player.country() == country ||
      find(old.begin(), old.end(), country) != old.end());

    bool byNBO = false;
    for (const auto& w: player.nboAll())
      if (w.prefixCountry() == country)
        byNBO = true;
    if (player.nboOld().prefixCountry() == country)
      byNBO = true;
    if (! player.nboRank(country).empty() ||
        ! player.nboIndex(country).empty())
      byNBO = true;

    if (! byCountry && ! byNBO)
      continue;

    if (playerDB.hasNew() && ! playerDB.isNew(wbf))
    {
      others.push_back(&player);
      continue;
    }

    Entry entry;
    entry.player = &player;
    const KeyRef ref = NationalMatch::ownKey(player);
    entry.nboNo = ref.no;
    entry.key = ref.key;
    entry.kind = (! byCountry ? Kind::NBO_ONLY :
      entry.nboNo.empty() ? Kind::COUNTRY_ONLY : Kind::BOTH);
    entries.push_back(move(entry));
  }

  sort(entries.begin(), entries.end(),
    [](const Entry& a, const Entry& b)
  {
    return a.player->wbf() < b.player->wbf();
  });

  for (auto& entry: entries)
  {
    if (entry.kind == Kind::COUNTRY_ONLY)
    {
      NationalMatch::findFits(entry);
      continue;
    }

    if (! entry.nboNo.empty())
    {
      const NationalPlayer * np = NationalMatch::lookup(entry.nboNo,
        entry.key);
      if (np)
      {
        entry.nboIndex = static_cast<size_t>(np - national->players().data());
        entry.nboMatch = NationalMatch::fitName(entry.player->name(), *np);
        if (np->name().getParts().empty())
          entry.nboMatch.grade = MatchGrade::MISMATCH;
      }
    }

    // The fits by name, to suggest the entry when the number fails.
    if (entry.kind == Kind::NBO_ONLY || entry.nboIndex == NO_INDEX ||
        entry.nboMatch.grade == MatchGrade::MISMATCH)
      NationalMatch::findFits(entry);
  }
}


NationalMatch::ByName NationalMatch::byName(const Entry& entry)
{
  if (entry.fits.empty())
    return ByName::NONE;
  if (entry.numBest > 1)
    return ByName::TIED;
  const NameMatch& m = entry.fits[0].match;
  return (fitScore(m) == 0 && m.notes.empty() && ! entry.fuzzySurname ?
    ByName::EXACT : ByName::INEXACT);
}


string NationalMatch::listLabel(const NationalPlayer& np) const
{
  if (! np.id().empty())
    return "ID " + np.id();
  if (np.rank())
    return "rank " + to_string(np.rank());
  if (np.index())
    return "index " + to_string(np.index());
  return "line " + to_string(np.lineNo());
}


string NationalMatch::nboNumber(const Player& player) const
{
  for (const auto& w: player.nboAll())
    if (w.nbo() == country && ! w.memberNo().empty())
      return w.memberNo();

  const NBONumber& old = player.nboOld();
  if (old.nbo() == country && ! old.memberNo().empty())
    return old.memberNo();
  return "";
}


NationalMatch::KeyRef NationalMatch::ownKey(const Player& player) const
{
  KeyRef ref;
  ref.no = NationalMatch::nboNumber(player);
  if (! ref.no.empty())
    return ref;

  const NBONumber& r = player.nboRank(country);
  if (! r.memberNo().empty())
    return {Key::RANK, r.memberNo()};

  const NBONumber& x = player.nboIndex(country);
  if (! x.memberNo().empty())
    return {Key::INDEX, x.memberNo()};
  return ref;
}


const NationalPlayer * NationalMatch::lookup(
  const string& no,
  const Key key) const
{
  if (no.empty())
    return nullptr;
  if (key == Key::NBO)
    return national->find(no);
  unsigned n;
  if (! parseUnsigned(no, n))
    return nullptr;
  return (key == Key::RANK ? national->findRank(n) :
    national->findIndex(n));
}


size_t NationalMatch::ownIndex(const Player& player) const
{
  const KeyRef ref = NationalMatch::ownKey(player);
  const NationalPlayer * np = NationalMatch::lookup(ref.no, ref.key);
  return (np ? static_cast<size_t>(np - national->players().data()) :
    NO_INDEX);
}


string NationalMatch::keyTag(const Key key)
{
  return (key == Key::NBO ? "NBO" : key == Key::RANK ? "NBO_RANK" :
    "NBO_INDEX");
}


string NationalMatch::keyWhat(const Key key)
{
  return (key == Key::NBO ? "an ID" : key == Key::RANK ? "a rank" :
    "an index");
}


string NationalMatch::nationalStr(const size_t index) const
{
  const NationalPlayer& np = national->players()[index];
  string s = NationalMatch::listLabel(np) + " | " + np.name().str();
  const string strength = strengthStr(np);
  if (! strength.empty())
    s += " | " + strength;
  return s;
}


string NationalMatch::summary() const
{
  size_t both = 0, countryOnly = 0, nboOnly = 0, exact = 0, inexact = 0,
    noID = 0, noFit = 0, placeholder = 0;
  size_t nameCounts[4] = {0, 0, 0, 0};
  for (const auto& e: entries)
  {
    if (e.kind == Kind::COUNTRY_ONLY)
    {
      countryOnly++;
      nameCounts[static_cast<unsigned>(NationalMatch::byName(e))]++;
      bool any = false;
      for (const auto& w: e.player->nboAll())
        if (w.prefixCountry() == country && w.empty())
          any = true;
      const NBONumber& old = e.player->nboOld();
      if (old.prefixCountry() == country && old.empty())
        any = true;
      if (any)
        placeholder++;
    }
    else if (e.kind == Kind::NBO_ONLY)
      nboOnly++;
    else
    {
      both++;
      if (e.nboIndex == NO_INDEX)
        noID++;
      else if (e.nboMatch.grade == MatchGrade::MISMATCH)
        noFit++;
      else if (fitScore(e.nboMatch) == 0)
        exact++;
      else
        inexact++;
    }
  }

  ostringstream ss;
  ss << "  " << entries.size() << (wbfDB->hasNew() ? " new" : "") <<
    " WBF players of " << country << "\n";
  ss << "  " << both << " with the country and an NBO number " <<
    "(or NBO_RANK or NBO_INDEX) of it: " <<
    exact << " exact, " << inexact << " fitting not exactly, " <<
    noFit << " not fitting, " << noID << " not an ID in the list\n";
  ss << "  " << countryOnly << " with only the country (" <<
    placeholder << " with an NBO placeholder of it), by name: " <<
    nameCounts[0] << " one exact fit, " << nameCounts[1] <<
    " one fit not exact, " << nameCounts[2] << " tied, " <<
    nameCounts[3] << " no fit\n";
  ss << "  " << nboOnly << " with only an NBO number of it\n";
  return ss.str();
}


void NationalMatch::writeEntry(
  ofstream& out,
  const Entry& entry,
  const size_t maxFits) const
{
  const Player& p = *entry.player;
  out << "WBF " << p.wbf() << " | " << p.name().str() << " | " <<
    p.country();
  for (const auto& c: p.countriesOld())
    out << " (was " << c << ")";
  out << " | " << p.gender().str();
  for (const auto& w: p.nboAll())
    out << " | NBO " << (w.empty() ? w.prefixCountry() + " placeholder" :
      w.str());
  const NBONumber& old = p.nboOld();
  if (! old.empty() || ! old.prefixCountry().empty())
    out << " | NBO_DEPRECATED " << (old.empty() ?
      old.prefixCountry() + " placeholder" : old.str());
  for (const auto& r: p.nboRanks())
    out << " | NBO_RANK " << r.str();
  for (const auto& x: p.nboIndices())
    out << " | NBO_INDEX " << x.str();
  out << "\n";

  const string label = NationalMatch::keyTag(entry.key);
  if (entry.nboIndex != NO_INDEX)
  {
    out << "  " << label << ": " <<
      NationalMatch::nationalStr(entry.nboIndex) << " | " <<
      entry.nboMatch.gradeStr();
    if (entry.nboMatch.grade != MatchGrade::MISMATCH)
    {
      out << " " << fitScore(entry.nboMatch);
      const string notes = notesStr(entry.nboMatch);
      if (! notes.empty())
        out << " | " << notes;
    }
    out << "\n";
  }
  else if (! entry.nboNo.empty())
    out << "  " << label << ": " << entry.nboNo << " is not " <<
      NationalMatch::keyWhat(entry.key) << " in the list\n";

  for (size_t i = 0; i < entry.fits.size() && i < maxFits; i++)
  {
    const Fit& f = entry.fits[i];
    out << "  by name: " << NationalMatch::nationalStr(f.index) << " | " <<
      f.match.gradeStr() << " " << fitScore(f.match);
    const string notes = notesStr(f.match);
    if (! notes.empty())
      out << " | " << notes;
    out << "\n";
  }
  if (entry.fits.size() > maxFits)
    out << "  ... " << entry.fits.size() - maxFits << " more by name\n";
}


bool NationalMatch::write(const string& fname) const
{
  ofstream out(fname);
  if (! out)
    return false;

  writeReportHead(out,
    "The WBF players of " + country + " checked against the national list",
    "WBF number | NAME | COUNTRY | GENDER | NBO numbers, then\n"
    "#   NBO: the list entry of the NBO number | grade score | notes\n"
    "#   by name: the best fits by name, if the number does not fit");
  out << "#\n"
    "# A player with the country (COUNTRY or COUNTRY_DEPRECATED) and a\n"
    "# NBO number of it (NBO, else NBO_DEPRECATED, else NBO_RANK for the\n"
    "# rank field of the list, else NBO_INDEX for its index field) must\n"
    "# fit the entry of that number.  With only the country (or an NBO\n"
    "# placeholder) the player is matched by name: an exact fit is\n"
    "# unique and perfect (no edits, initials or missing given names).\n"
    "# Only an NBO number of the country should not happen.\n";

  out << "\n" << NationalMatch::summary();

  const auto& list = national->players();
  vector<const Entry *> noID, noFit, inexact, nboOnly, deaths, genders;
  map<string, vector<const Entry *>> byNumber;

  for (const auto& e: entries)
  {
    if (e.kind == Kind::NBO_ONLY)
    {
      nboOnly.push_back(&e);
      continue;
    }
    if (e.kind != Kind::BOTH)
      continue;

    byNumber[NationalMatch::keyTag(e.key) + " " + e.nboNo].push_back(&e);
    if (e.nboIndex == NO_INDEX)
      noID.push_back(&e);
    else if (e.nboMatch.grade == MatchGrade::MISMATCH)
      noFit.push_back(&e);
    else
    {
      if (fitScore(e.nboMatch) != 0)
        inexact.push_back(&e);

      const PlayerGender& g = list[e.nboIndex].gender();
      if (! g.empty() && g != e.player->gender())
        genders.push_back(&e);

      const unsigned died = e.player->years().deathLatest();
      for (const auto& pt: list[e.nboIndex].strength().points())
        if (died != 0 && pt.value > 0. && pt.year > died)
        {
          deaths.push_back(&e);
          break;
        }
    }
  }

  vector<const Entry *> shared;
  for (const auto& [no, es]: byNumber)
    if (es.size() > 1)
      shared.insert(shared.end(), es.begin(), es.end());

  auto section = [&](
    const string& heading,
    const vector<const Entry *>& v,
    const size_t maxFits)
  {
    writeReportSection(out, heading, v.size());
    for (const auto * e: v)
      NationalMatch::writeEntry(out, *e, maxFits);
  };

  section("The name does not fit the entry of the NBO number", noFit, 3);
  section("The NBO number is not an ID (or rank or index) in the list",
    noID, 3);
  section("Several WBF players with the same NBO number", shared, 0);
  section("The name fits the entry of the NBO number, but not exactly",
    inexact, 0);
  writeReportSection(out, "GENDER differs from the list", genders.size());
  for (const auto * e: genders)
  {
    NationalMatch::writeEntry(out, *e, 0);
    out << "  Gender in the list: " <<
      list[e->nboIndex].gender().str() << "\n";
  }

  section("Died before a year with points in the list", deaths, 0);
  section("Only an NBO number of " + country + ", not the country",
    nboOnly, 3);

  // The players with only the country, by how they fit by name.
  vector<const Entry *> byNames[4];
  for (const auto& e: entries)
    if (e.kind == Kind::COUNTRY_ONLY)
      byNames[static_cast<unsigned>(NationalMatch::byName(e))].push_back(&e);

  auto nameSection = [&](
    const string& heading,
    const vector<const Entry *>& v,
    const size_t maxFits)
  {
    writeReportSection(out, heading, v.size());
    for (const auto * e: v)
    {
      NationalMatch::writeEntry(out, *e, maxFits);
      if (e->fits.empty() || e->numBest > 1)
        continue;
      const PlayerGender& g = list[e->fits[0].index].gender();
      const PlayerGender& pg = e->player->gender();
      if ((g.isMale() && pg.isFemale()) || (g.isFemale() && pg.isMale()))
        out << "  Gender in the list: " << g.str() << "\n";
    }
  };

  nameSection("Only the country: one exact fit by name", byNames[0], 1);
  nameSection("Only the country: one fit by name, not exact",
    byNames[1], 3);
  nameSection("Only the country: tied fits by name", byNames[2], 5);
  nameSection("Only the country: no fit by name", byNames[3], 0);

  return true;
}


void NationalMatch::runReverse(const PlayerIndex& playerIndex)
{
  reverses.clear();
  reverseGenders.clear();
  revCounts = ReverseCounts();
  const auto& list = national->players();

  // The list entries that some WBF player has as an NBO number (or
  // NBO_RANK or NBO_INDEX) of the country.
  vector<const Player *> linking = others;
  for (const auto& e: entries)
    linking.push_back(e.player);

  unordered_set<size_t> linked;
  for (const Player * lp: linking)
  {
    for (const auto& w: lp->nboAll())
      if (w.nbo() == country && ! w.memberNo().empty())
      {
        const NationalPlayer * np = national->find(w.memberNo());
        if (np)
          linked.insert(static_cast<size_t>(np - list.data()));
      }
    const NBONumber& old = lp->nboOld();
    if (old.nbo() == country && ! old.memberNo().empty())
    {
      const NationalPlayer * np = national->find(old.memberNo());
      if (np)
        linked.insert(static_cast<size_t>(np - list.data()));
    }
    for (const auto& [nbo, key]: {
        make_pair(&lp->nboRank(country), Key::RANK),
        make_pair(&lp->nboIndex(country), Key::INDEX)})
    {
      if (nbo->empty())
        continue;
      const NationalPlayer * np = NationalMatch::lookup(nbo->memberNo(),
        key);
      if (np)
        linked.insert(static_cast<size_t>(np - list.data()));
    }
  }

  const NameSearch search(playerIndex);

  for (size_t i = 0; i < list.size(); i++)
  {
    const NationalPlayer& np = list[i];
    if (linked.count(i))
    {
      revCounts.linked++;
      continue;
    }
    if (np.name().getParts().empty())
    {
      revCounts.noName++;
      continue;
    }
    revCounts.searched++;

    // Both ways of writing umlauts, the better result.
    SearchResult result;
    for (const bool shortUmlauts: {false, true})
    {
      SearchQuery query;
      query.name = NationalMatch::queryName(np, shortUmlauts);
      query.country = country;
      SearchResult r = search.find(query);
      if (result.hits.empty() || (! r.hits.empty() &&
          r.hits[0].score < result.hits[0].score))
        result = move(r);
    }

    if (result.outcome == SearchOutcome::NONE)
    {
      revCounts.none++;
      continue;
    }
    if (result.outcome == SearchOutcome::AMBIGUOUS)
    {
      revCounts.tied++;
      continue;
    }

    const Player& player = playerIndex.player(result.hits[0].id);
    const NameMatch match = NationalMatch::fitName(player.name(), np);
    if (match.grade != MatchGrade::EXACT || fitScore(match) != 0 ||
        ! match.notes.empty())
    {
      revCounts.notExact++;
      continue;
    }

    // A member number (or rank or index) of the country, not a
    // placeholder.
    const bool hasNBO = ! NationalMatch::ownKey(player).no.empty();
    if (hasNBO)
      revCounts.hasNBO++;

    // The player's name the other way: exactly this entry fits, apart
    // from the player's own entry by NBO number or rank, if any.
    Entry probe;
    probe.player = &player;
    NationalMatch::findFits(probe);
    const size_t own = NationalMatch::ownIndex(player);
    size_t perfect = 0;
    bool self = false;
    for (const auto& f: probe.fits)
      if (fitScore(f.match) == 0 && f.index != own)
      {
        perfect++;
        if (f.index == i)
          self = true;
      }
    if (perfect != 1 || ! self)
    {
      revCounts.listTwins++;
      continue;
    }

    // With a file of new players, only pairs with them are of
    // interest.
    if (wbfDB->hasNew() && ! wbfDB->isNew(player.wbf()))
    {
      revCounts.notNew++;
      continue;
    }

    Reverse rev;
    rev.index = i;
    rev.player = &player;
    rev.otherID = hasNBO;
    const auto& old = player.countriesOld();
    rev.hasCountry = (player.country() == country ||
      find(old.begin(), old.end(), country) != old.end());
    const auto * ke = playerIndex.surname(player.name().surnameKey(false));
    rev.wbfSurnames = (ke ? ke->players.size() : 0);
    const auto it = bySurname.find(np.name().surnameKey(false));
    rev.listSurnames = (it == bySurname.end() ? 0 : it->second.size());

    const PlayerGender& g = np.gender();
    const PlayerGender& pg = player.gender();
    if ((g.isMale() && pg.isFemale()) || (g.isFemale() && pg.isMale()))
    {
      revCounts.gender++;
      reverseGenders.push_back(rev);
      continue;
    }

    reverses.push_back(rev);
  }
}


string NationalMatch::reverseSummary() const
{
  size_t withCountry = 0, otherID = 0;
  for (const auto& r: reverses)
    if (r.otherID)
      otherID++;
    else if (r.hasCountry)
      withCountry++;

  const ReverseCounts& c = revCounts;
  ostringstream ss;
  ss << "  " << c.linked << " list players are some WBF player's NBO " <<
    "number (or NBO_RANK or NBO_INDEX), " << c.noName <<
    " have no name, " << c.searched << " searched in the WBF file\n";
  ss << "  Left out: " << c.none << " not found, " << c.tied <<
    " tied, " << c.notExact << " not exact, " << c.listTwins <<
    " whose WBF name fits several list players, " << c.gender <<
    " with other genders";
  if (wbfDB->hasNew())
    ss << ", " << c.notNew << " pairs with players that are not new";
  ss << "\n";
  ss << "  Kept: " << withCountry << " WBF players of " << country <<
    " without the number, " << reverses.size() - withCountry - otherID <<
    " of other countries, " << otherID << " with another NBO number of " <<
    country << " (two IDs?)\n";
  return ss.str();
}


bool NationalMatch::writeReverse(const string& fname) const
{
  ofstream out(fname);
  if (! out)
    return false;

  writeReportHead(out,
    "The national list of " + country + " searched in the WBF file, " +
    "only exact and unique pairs",
    "list ID | list name | gender | points | clubs\n"
    "#   WBF number | NAME | COUNTRY (was ...) | GENDER | NBO numbers | "
    "years played | surname in WBF/list");
  out << "#\n"
    "# Only list players whose entry is no WBF player's NBO number (or\n"
    "# NBO_RANK or NBO_INDEX) are searched.  A pair is kept if the WBF\n"
    "# player is the unique best hit, the names fit exactly both ways\n"
    "# (no other list player fits) and the genders do not contradict.\n"
    "# Common surnames (the counts at the end) are the weakest evidence.\n"
    "# Players with another NBO number of " << country <<
    " are listed last.\n";
  out << "\n" << NationalMatch::reverseSummary();

  const auto& list = national->players();
  auto writeOne = [&](const Reverse& r)
  {
    const NationalPlayer& np = list[r.index];
    out << NationalMatch::listLabel(np) << " | " << np.name().str() << " | " <<
      (np.gender().empty() ? "-" : np.gender().str());
    const string strength = strengthStr(np);
    out << " | " << (strength.empty() ? "-" : strength) << " | ";
    for (size_t k = 0; k < np.clubs().size(); k++)
      out << (k ? "," : "") << np.clubs()[k];
    out << "\n";

    const Player& p = *r.player;
    out << "  WBF " << p.wbf() << " | " << p.name().str() << " | " <<
      p.country();
    for (const auto& c: p.countriesOld())
      out << " (was " << c << ")";
    out << " | " << p.gender().str();
    for (const auto& w: p.nboAll())
      out << " | NBO " << (w.empty() ? w.prefixCountry() + " placeholder" :
        w.str());
    for (const auto& r: p.nboRanks())
      out << " | NBO_RANK " << r.str();
    for (const auto& x: p.nboIndices())
      out << " | NBO_INDEX " << x.str();
    const auto& y = p.years();
    if (y.playedFrom())
      out << " | " << y.playedFrom() << "-" << y.playedTo();
    out << " | surname " << r.wbfSurnames << "/" << r.listSurnames << "\n";
  };

  // Rare surnames first, then by points.
  auto ordered = [&](const bool hasCountry)
  {
    vector<const Reverse *> v;
    for (const auto& r: reverses)
      if (! r.otherID && r.hasCountry == hasCountry)
        v.push_back(&r);
    stable_sort(v.begin(), v.end(), [&](const Reverse * a,
      const Reverse * b)
    {
      const size_t fa = a->wbfSurnames * a->listSurnames;
      const size_t fb = b->wbfSurnames * b->listSurnames;
      return fa < fb;
    });
    return v;
  };

  const auto with = ordered(true);
  writeReportSection(out, "WBF players of " + country +
    " without the NBO number: the list entry would give it", with.size());
  for (const auto * r: with)
    writeOne(*r);

  const auto without = ordered(false);
  writeReportSection(out, "WBF players of other countries: maybe members "
    "of " + country + " for a while, rare surnames first", without.size());
  for (const auto * r: without)
    writeOne(*r);

  size_t numOther = 0;
  for (const auto& r: reverses)
    if (r.otherID)
      numOther++;
  writeReportSection(out, "WBF players with another NBO number of " +
    country + ": two IDs in the list for one person?", numOther);
  for (const auto& r: reverses)
    if (r.otherID)
    {
      writeOne(r);
      const KeyRef ref = NationalMatch::ownKey(*r.player);
      const NationalPlayer * other = NationalMatch::lookup(ref.no, ref.key);
      out << "  " << NationalMatch::keyTag(ref.key) << " " << country <<
        " " << ref.no << ": " << (other ? other->name().str() + " | " +
          strengthStr(*other) : NationalMatch::keyWhat(ref.key) +
          " not in the list") << "\n";
    }

  writeReportSection(out, "Left out: the genders contradict",
    reverseGenders.size());
  for (const auto& r: reverseGenders)
    writeOne(r);

  return true;
}
