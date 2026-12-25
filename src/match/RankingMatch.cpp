/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <unordered_map>

#include "RankingMatch.h"
#include "../playerdb/Player.h"
#include "../playerdb/PlayerDB.h"
#include "../tags/TagCodes.h"
#include "../util/Report.h"
#include "../util/utils.h"


namespace
{
  const vector<string> LIST_NAMES = {"open", "mixed", "senior", "women"};

  const string HEADER = "Rank|Title|Name|Country|MP|PP";
  const string HEADER_WBF = "WBF|" + HEADER;
  const string HEADER_EBL = "EBL|" + HEADER;  // The same numbers
  const size_t NUM_FIELDS = 6;

  enum Field { F_RANK, F_TITLE, F_NAME, F_COUNTRY, F_MP, F_PP };

  const string ISSUE_NAMES[] =
  {
    "row repeated in the ranking",
    "same player as another row",
    "country not the player's",
    "man in the women's list",
    "name not exact"
  };

  const string CHECK_NAMES[] =
  {
    "right",
    "WBF field not a number",
    "WBF number not in wbf.txt",
    "WBF number deprecated",
    "search finds nobody",
    "search finds another player",
    "tied, the number among the best",
    "tied, the number not among the best",
    "the number, but too weak a fit"
  };

  string wbfStr(const unsigned wbf)
  {
    return wbf ? to_string(wbf) : "?";
  }
}


bool RankingMatch::readList(
  List& list,
  const TagCodes& countries)
{
  string buffer;
  if (! readFile(list.file, buffer))
  {
    cout << "Cannot read " << list.file << "\n";
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);
  if (lines.empty())
  {
    cout << list.file << ": empty\n";
    return false;
  }

  // Without the WBF field, or with it (by hand or from an earlier run,
  // also as EBL).
  const string head = trimmed(string(lines[0]));
  size_t skip;
  if (head == HEADER)
    skip = 0;
  else if (head == HEADER_WBF || head == HEADER_EBL)
  {
    skip = 1;
    list.checking = true;
  }
  else
  {
    cout << list.file << ": unexpected header " << head << "\n";
    return false;
  }

  bool ok = true;
  for (size_t i = 1; i < lines.size(); i++)
  {
    const string line(lines[i]);
    if (trimmed(line).empty())
      continue;

    vector<string> parts;
    splitTrimmed(line, "|", parts);
    if (parts.size() != NUM_FIELDS + skip)
    {
      cout << list.file << " line " << i+1 << ": " << parts.size() <<
        " fields\n";
      ok = false;
      continue;
    }

    Row row;
    row.lineNo = i+1;
    row.fields.assign(parts.begin() + skip, parts.end());
    if (skip)
      row.given = parts[0];

    const string& cname = row.fields[F_COUNTRY];
    row.code = countries.codeInFields({"display", "aliases"}, cname);
    if (row.code.empty())
      unknownCountries[cname]++;

    list.rows.push_back(move(row));
  }
  return ok;
}


void RankingMatch::matchList(
  List& list,
  const PlayerIndex& index)
{
  const NameSearch search(index);
  const bool women = (list.name == "women");

  for (auto& row: list.rows)
  {
    SearchQuery query;
    query.name = row.fields[F_NAME];
    query.country = row.code;
    query.women = women;
    row.result = search.find(query);

    switch (row.result.outcome)
    {
      case SearchOutcome::UNIQUE:
        if (row.result.hits[0].score > MAX_SCORE)
        {
          list.numWeak++;
          break;
        }
        row.wbf = index.player(row.result.hits[0].id).wbf();
        list.numFound++;
        break;
      case SearchOutcome::AMBIGUOUS:
        list.numTied++;
        break;
      default:
        list.numNone++;
        break;
    }

    if (! row.wbf)
      missingByCountry[row.code.empty() ? row.fields[F_COUNTRY] :
        row.code]++;
  }

  checkList(list, index);
}


void RankingMatch::checkList(
  List& list,
  const PlayerIndex& index)
{
  const bool women = (list.name == "women");

  unordered_map<unsigned, vector<size_t>> byWBF;
  for (size_t r = 0; r < list.rows.size(); r++)
    if (list.rows[r].wbf)
      byWBF[list.rows[r].wbf].push_back(r);

  for (auto& row: list.rows)
  {
    if (! row.wbf)
      continue;

    for (const size_t r: byWBF[row.wbf])
    {
      const Row& other = list.rows[r];
      if (&other == &row)
        continue;
      if (other.fields == row.fields)
        row.issues |= ISSUE_REPEAT;
      else
      {
        row.issues |= ISSUE_SAME_PLAYER;
        unsigned rank;
        parseUnsigned(other.fields[F_RANK], rank);
        row.sameAs.push_back(rank);
      }
    }

    const SearchHit& hit = row.result.hits[0];
    const Player& player = index.player(hit.id);

    if (! row.code.empty() && player.country() != row.code)
    {
      const auto& old = player.countriesOld();
      if (find(old.begin(), old.end(), row.code) == old.end())
        row.issues |= ISSUE_COUNTRY;
    }

    if (women && player.gender().isMale())
      row.issues |= ISSUE_MAN;

    if (hit.match.grade != MatchGrade::EXACT || hit.match.distance ||
        ! hit.match.notes.empty())
      row.issues |= ISSUE_NAME;

    for (size_t b = 0; b < NUM_ISSUES; b++)
      if (row.issues & (1u << b))
        list.numIssue[b]++;
  }
}


void RankingMatch::checkGiven(
  List& list,
  const PlayerDB& playerDB,
  const PlayerIndex& index)
{
  for (auto& row: list.rows)
  {
    row.check = RankingMatch::judgeGiven(row, playerDB, index);
    list.numCheck[static_cast<size_t>(row.check)]++;
  }
}


RankingMatch::Check RankingMatch::judgeGiven(
  Row& row,
  const PlayerDB& playerDB,
  const PlayerIndex& index)
{
  unsigned wbf;
  if (! parseUnsigned(row.given, wbf) || wbf == 0)
    return Check::MISSING;

  bool old = false;
  const Player * player = playerDB.find(wbf, old);
  if (! player)
    return Check::UNKNOWN;

  row.givenWBF = player->wbf();
  row.givenName = player->name().str();
  row.givenGrade = compareNames(player->name(),
    row.fields[F_NAME]).gradeStr();
  if (old)
    return Check::DEPRECATED;

  const auto& r = row.result;
  auto hitWBF = [&](const SearchHit& h) { return index.player(h.id).wbf(); };

  switch (r.outcome)
  {
    case SearchOutcome::NONE:
      return Check::NONE;

    case SearchOutcome::UNIQUE:
      if (hitWBF(r.hits[0]) != row.givenWBF)
        return Check::OTHER;
      return r.hits[0].score > MAX_SCORE ? Check::WEAK : Check::OK;

    default:
      for (const auto& h: r.hits)
      {
        if (h.score >= r.hits[0].score + NameSearch::MARGIN)
          break;
        if (hitWBF(h) == row.givenWBF)
          return Check::TIED_WITH;
      }
      return Check::TIED_WITHOUT;
  }
}


bool RankingMatch::run(
  const string& dir,
  const TagCodes& countries,
  const PlayerDB& playerDB,
  const PlayerIndex& index)
{
  lists.clear();
  unknownCountries.clear();
  missingByCountry.clear();

  bool ok = true;
  for (const auto& name: LIST_NAMES)
  {
    List list;
    list.name = name;
    list.file = dir + "/" + name + ".txt";
    if (! readList(list, countries))
      ok = false;
    if (list.rows.empty())
      continue;

    matchList(list, index);
    if (list.checking)
      checkGiven(list, playerDB, index);
    lists.push_back(move(list));
  }
  return ok;
}


string RankingMatch::summary() const
{
  ostringstream ss;
  for (const auto& list: lists)
  {
    ss << "  " << left << setw(8) << list.name << right <<
      setw(6) << list.rows.size() << " rows: " <<
      setw(5) << list.numFound << " found, " <<
      setw(4) << list.numTied << " tied, " <<
      setw(4) << list.numWeak << " weak, " <<
      setw(5) << list.numNone << " not found\n";
    ss << "  " << setw(14) << "" << "found, to check:";
    for (size_t b = 0; b < NUM_ISSUES; b++)
      ss << " " << list.numIssue[b] << " " << ISSUE_NAMES[b] <<
        (b + 1 < NUM_ISSUES ? "," : "\n");
  }

  if (! unknownCountries.empty())
  {
    ss << "  Countries not in countries.txt:";
    for (const auto& [c, n]: unknownCountries)
      ss << " " << c << " (" << n << ")";
    ss << "\n";
  }
  return ss.str();
}


void RankingMatch::writeRow(
  ostream& out,
  const List& list,
  const Row& row,
  const PlayerIndex& index) const
{
  out << left << setw(6) << list.name << right << setw(5) <<
    row.fields[F_RANK] << " | " << wbfStr(row.wbf) << " | " <<
    row.fields[F_NAME] << " | " <<
    (row.code.empty() ? "\"" + row.fields[F_COUNTRY] + "\"" : row.code) <<
    " " << row.fields[F_MP] << " |";

  if (! row.sameAs.empty())
  {
    out << " also rank";
    for (const unsigned r: row.sameAs)
      out << " " << r;
    out << " |";
  }

  for (const auto& h: row.result.hits)
  {
    const Player& p = index.player(h.id);
    out << " " << p.wbf() << " " << p.name().str() << " [" <<
      h.score << " " << p.country() << " " <<
      p.gender().str() << " " << h.match.gradeStr();
    const string notes = h.match.notesStr();
    if (! notes.empty())
      out << ": " << notes;
    out << "];";
  }
  out << "\n";
}


template<class Test>
void RankingMatch::writeSection(
  ostream& out,
  const PlayerIndex& index,
  const string& heading,
  Test test) const
{
  size_t count = 0;
  for (const auto& list: lists)
    for (const auto& row: list.rows)
      if (test(list, row))
        count++;

  writeReportSection(out, heading, count);
  for (const auto& list: lists)
    for (const auto& row: list.rows)
      if (test(list, row))
        writeRow(out, list, row, index);
}


bool RankingMatch::writeList(const List& list)
{
  ofstream out(list.file);
  if (! out)
    return false;

  out << HEADER_WBF << "\n";
  for (const auto& row: list.rows)
  {
    out << wbfStr(row.wbf);
    for (const auto& f: row.fields)
      out << "|" << f;
    out << "\n";
  }
  return static_cast<bool>(out);
}


bool RankingMatch::write(
  const string& fname,
  const PlayerIndex& index) const
{
  bool ok = true;
  for (const auto& list: lists)
    if (! list.checking && ! writeList(list))
    {
      cout << "Cannot write " << list.file << "\n";
      ok = false;
    }

  ofstream out(fname);
  if (! out)
    return false;

  writeReportHead(out, "The WBF rankings matched to the WBF file by name "
    "and country.",
    "list rank | WBF or ? | name in the ranking | country MP | "
    "[also rank ... |] hits: wbf NAME [score country gender grade: "
    "notes]; best first");
  out << "\n" << summary();

  if (! missingByCountry.empty())
  {
    vector<pair<string, size_t>> v(missingByCountry.begin(),
      missingByCountry.end());
    stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b)
    {
      return a.second > b.second;
    });
    out << "\n? rows by country:";
    for (size_t i = 0; i < v.size(); i++)
      out << (i % 10 ? " " : "\n  ") << v[i].first << " " << v[i].second;
    out << "\n";
  }

  writeSection(out, index, "Not found", [](const List&, const Row& r)
  {
    return r.result.outcome == SearchOutcome::NONE;
  });
  writeSection(out, index, "Tied", [](const List&, const Row& r)
  {
    return r.result.outcome == SearchOutcome::AMBIGUOUS;
  });
  writeSection(out, index, "Weak (score above " + to_string(MAX_SCORE) +
    ")", [](const List&, const Row& r)
  {
    return r.result.outcome == SearchOutcome::UNIQUE && ! r.wbf;
  });

  for (size_t b = 0; b < NUM_ISSUES; b++)
  {
    const unsigned bit = 1u << b;
    string heading = "Found, " + ISSUE_NAMES[b];
    writeSection(out, index, heading, [bit](const List&, const Row& r)
    {
      return (r.issues & bit) != 0;
    });
  }

  return ok && static_cast<bool>(out);
}


bool RankingMatch::matching() const
{
  return any_of(lists.begin(), lists.end(),
    [](const List& l) { return ! l.checking; });
}


bool RankingMatch::checking() const
{
  return any_of(lists.begin(), lists.end(),
    [](const List& l) { return l.checking; });
}


string RankingMatch::checkSummary() const
{
  ostringstream ss;
  for (const auto& list: lists)
  {
    if (! list.checking)
      continue;
    ss << "  " << left << setw(8) << list.name << right <<
      setw(6) << list.rows.size() << " rows checked:";
    for (size_t c = 0; c < NUM_CHECKS; c++)
      if (c == 0 || list.numCheck[c])
        ss << (c ? ", " : " ") << list.numCheck[c] << " " << CHECK_NAMES[c];
    ss << "\n";
  }
  return ss.str();
}


void RankingMatch::writeCheckRow(
  ostream& out,
  const List& list,
  const Row& row,
  const PlayerIndex& index) const
{
  out << left << setw(6) << list.name << right << setw(5) <<
    row.fields[F_RANK] << " | line " << row.lineNo << " | " <<
    row.fields[F_NAME] << " | " <<
    (row.code.empty() ? "\"" + row.fields[F_COUNTRY] + "\"" : row.code) <<
    " | WBF " << (row.given.empty() ? "(empty)" : row.given);
  if (row.givenWBF)
  {
    if (to_string(row.givenWBF) != row.given)
      out << " -> " << row.givenWBF;
    out << " " << row.givenName << " (" << row.givenGrade << ")";
  }
  out << " | hits:";

  for (const auto& h: row.result.hits)
  {
    const Player& p = index.player(h.id);
    out << " " << p.wbf() << " " << p.name().str() << " [" <<
      h.score << " " << p.country() << " " <<
      p.gender().str() << " " << h.match.gradeStr();
    const string notes = h.match.notesStr();
    if (! notes.empty())
      out << ": " << notes;
    out << "];";
  }
  out << "\n";
}


bool RankingMatch::writeCheck(
  const string& fname,
  const PlayerIndex& index) const
{
  ofstream out(fname);
  if (! out)
    return false;

  writeReportHead(out, "The WBF numbers in the WBF rankings, checked "
    "against a search of the WBF file by name and country.",
    "list rank | line in the file | name | country | WBF as written "
    "[-> current] NAME (grade) | hits: wbf NAME [score country gender "
    "grade: notes]; best first");
  out << "\n" << checkSummary();

  for (size_t c = 1; c < NUM_CHECKS; c++)
  {
    size_t count = 0;
    for (const auto& list: lists)
      if (list.checking)
        count += list.numCheck[c];
    writeReportSection(out, CHECK_NAMES[c], count);
    for (const auto& list: lists)
      if (list.checking)
        for (const auto& row: list.rows)
          if (static_cast<size_t>(row.check) == c)
            writeCheckRow(out, list, row, index);
  }
  return static_cast<bool>(out);
}
