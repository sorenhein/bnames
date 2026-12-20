/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

// The tournament file looks like this.
//
//   MEET World Team Championships        <- tournament header
//   TOURNAMENT_NAME Bermuda Bowl
//   ...
//   YEAR 1995                            <- optional here
//
//   ------------------------------       <- each stage starts so
//
//   YEAR 1995                            <- stage header
//   DATE_START 1995-10-08
//   DATE_END 1995-10-10
//   STAGE Final                          <- optional
//
//   INSTANCE 1                           <- optional sub-header
//
//   BBONO 7886                           <- a BBO file
//   DATE_ADDED 1995-10-08
//   BOARDS 1 16 | 333 lines
//   ...
//
//   ==============================       <- after each tournament
//
// After the last tournament comes a summary of names and counts,
// ending in "Number of matches <n>".


#include <iostream>
#include <algorithm>
#include <unordered_set>
#include <map>
#include <climits>

#include "TournamentDB.h"

#include "../control/Options.h"
#include "../util/utils.h"


// Tags in each kind of paragraph.

static const unordered_set<string_view> HEADER_TAGS =
{
  "MEET", "MEET_ORDINAL", "TOURNAMENT_NAME", "ORDINAL",
  "ORIGIN", "ORGANIZATION", "ZONE", "COUNTRY", "REGION", "CITY",
  "LOCALITY", "CLUB", "SPONSOR", "PERSON",
  "FORM", "SCORING", "AGE", "GENDER",
  "YEAR", "DATE_START", "DATE_END"
};

static const vector<string_view> HEADER_MANDATORY =
{
  "TOURNAMENT_NAME", "SCORING", "FORM", "AGE", "GENDER"
};

static const unordered_set<string_view> STAGE_TAGS =
{
  "YEAR", "DATE_START", "DATE_END", "STAGE", "MOVEMENT", "WEEKEND"
};

// One-line paragraphs between BBO paragraphs, such as INSTANCE 1.
static const unordered_set<string_view> SUBHEADER_TAGS =
{
  "INSTANCE", "GROUP", "PLACE", "SECTION", "FLIGHT"
};

static const vector<string_view> BBO_MANDATORY =
{
  "BBONO", "DATE_ADDED", "BOARDS"
};


static void reportError(
  const size_t lineNo,
  const string& msg,
  const string_view line = string_view())
{
  cerr << "Tournament file, line " << lineNo << ": " << msg;
  if (! line.empty())
    cerr << ": '" << line << "'";
  cerr << "\n";
}


// 1995, or 2012F if a letter is already given.
static bool isYear(const string_view s)
{
  unsigned y;
  if (s.size() == 5 && s[4] >= 'A' && s[4] <= 'Z')
    return parseYear(s.substr(0, 4), y);
  return s.size() == 4 && parseYear(s, y);
}


TournamentDB::TournamentDB()
{
  TournamentDB::reset();
}


void TournamentDB::reset()
{
  tournaments.clear();
  bbos.clear();
  numTournaments = 0;
  skips.clear();
  skipsSeen.clear();
}


size_t TournamentDB::size() const
{
  return numTournaments;
}


size_t TournamentDB::sizeBBO() const
{
  return bbos.size();
}


const Tournament * TournamentDB::find(
  const string& name,
  const string& year) const
{
  const auto it = tournaments.find(name);
  if (it == tournaments.end())
    return nullptr;

  const auto it2 = it->second.find(year);
  return (it2 == it->second.end() ? nullptr : &it2->second);
}


const BBOEntry * TournamentDB::findBBO(const string& bbono) const
{
  const auto it = bbos.find(bbono);
  return (it == bbos.end() ? nullptr : &it->second);
}


bool TournamentDB::parseHeader(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  Tournament& tournament,
  string& headerYear) const
{
  vector<pair<size_t, size_t>> paras;
  splitParagraphs(lines, begin, end, paras);

  if (paras.size() != 1)
  {
    reportError(begin + 1, "Tournament header is not one paragraph");
    return false;
  }

  const auto [pbegin, pend] = paras[0];
  tournament.lineNo = pbegin + 1;

  bool ok = true;
  unordered_set<string_view> seen;

  for (size_t i = pbegin; i < pend; i++)
  {
    string_view tag, value;
    splitOnce(lines[i], ' ', tag, value);

    if (HEADER_TAGS.count(tag) == 0)
    {
      reportError(i + 1, "Unknown tournament tag", lines[i]);
      ok = false;
      continue;
    }

    if (tag != "CLUB" && ! seen.insert(tag).second)
    {
      reportError(i + 1, "Repeated tournament tag", lines[i]);
      ok = false;
      continue;
    }

    if (tag == "TOURNAMENT_NAME")
      tournament.name = value;
    else if (tag == "YEAR")
    {
      if (! isYear(value))
      {
        reportError(i + 1, "Bad year", lines[i]);
        ok = false;
      }
      headerYear = value;
    }
    else
    {
      if (tag == "DATE_START" || tag == "DATE_END")
      {
        if (! (tag == "DATE_START" ? tournament.dateStart :
            tournament.dateEnd).set(value))
        {
          reportError(i + 1, "Bad date", lines[i]);
          ok = false;
        }
      }
      else if (tag == "AGE")
        tournament.age = value;
      else if (tag == "GENDER")
        tournament.gender = value;
      else if (tag == "CITY")
        tournament.city = value;
      tournament.fields.emplace_back(tag, value);
    }
  }

  for (const auto& tag: HEADER_MANDATORY)
  {
    if (seen.count(tag) == 0)
    {
      reportError(pbegin + 1, "Tournament lacks " + string(tag),
        lines[pbegin]);
      ok = false;
    }
  }

  return ok;
}


bool TournamentDB::parseStage(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  Stage& stage,
  size_t& numBBO) const
{
  vector<pair<size_t, size_t>> paras;
  splitParagraphs(lines, begin, end, paras);

  if (paras.empty())
  {
    reportError(begin + 1, "Empty stage");
    return false;
  }

  bool ok = true;

  // The stage header.
  const auto [hbegin, hend] = paras[0];
  unordered_set<string_view> seen;

  for (size_t i = hbegin; i < hend; i++)
  {
    string_view tag, value;
    splitOnce(lines[i], ' ', tag, value);

    if (STAGE_TAGS.count(tag) == 0)
    {
      reportError(i + 1, "Unknown stage tag", lines[i]);
      ok = false;
      continue;
    }

    if (! seen.insert(tag).second)
    {
      reportError(i + 1, "Repeated stage tag", lines[i]);
      ok = false;
      continue;
    }

    if (tag == "YEAR")
    {
      if (! isYear(value))
      {
        reportError(i + 1, "Bad year", lines[i]);
        ok = false;
      }
      stage.year = value;
    }
    else if (tag == "DATE_START" || tag == "DATE_END")
    {
      if (! (tag == "DATE_START" ? stage.dateStart : stage.dateEnd).set(value))
      {
        reportError(i + 1, "Bad date", lines[i]);
        ok = false;
      }
    }
    else if (tag == "STAGE")
      stage.stage = value;
    else
      stage.fields.emplace_back(tag, value);
  }

  if (stage.dateStart.empty() || stage.dateEnd.empty())
  {
    reportError(hbegin + 1, "Stage lacks DATE_START or DATE_END",
      lines[hbegin]);
    ok = false;
  }

  // Sub-headers and BBO paragraphs.  Other BBO tags are not kept yet.
  for (size_t p = 1; p < paras.size(); p++)
  {
    const auto [pbegin, pend] = paras[p];

    string_view tag, value;
    splitOnce(lines[pbegin], ' ', tag, value);

    if (SUBHEADER_TAGS.count(tag))
    {
      if (pend - pbegin != 1)
      {
        reportError(pbegin + 1, "Sub-header is not one line",
          lines[pbegin]);
        ok = false;
      }
      continue;
    }

    if (tag != "BBONO")
    {
      reportError(pbegin + 1, "Expected BBONO", lines[pbegin]);
      ok = false;
      continue;
    }

    numBBO++;

    if (! isDigits(value))
    {
      reportError(pbegin + 1, "Bad BBO number", lines[pbegin]);
      ok = false;
      continue;
    }

    unordered_set<string_view> bseen;
    for (size_t i = pbegin; i < pend; i++)
    {
      string_view btag, bvalue;
      splitOnce(lines[i], ' ', btag, bvalue);
      bseen.insert(btag);
    }

    for (const auto& btag: BBO_MANDATORY)
    {
      if (bseen.count(btag) == 0)
      {
        reportError(pbegin + 1, "BBO entry lacks " + string(btag),
          lines[pbegin]);
        ok = false;
      }
    }

    const string bbono(value);
    if (skips.count(bbono))
    {
      skipsSeen.insert(bbono);
      continue;
    }

    if (std::find(stage.bbonos.begin(), stage.bbonos.end(), bbono) !=
        stage.bbonos.end())
    {
      reportError(pbegin + 1, "BBONO repeated in the same stage" +
        (stage.stage.empty() ? string("") : " " + stage.stage),
        lines[pbegin]);
      ok = false;
      continue;
    }

    stage.bbonos.push_back(bbono);
  }

  return ok;
}


bool TournamentDB::parseTournament(
  const vector<string_view>& lines,
  const size_t begin,
  const size_t end,
  Tournament& tournament,
  size_t& numBBO) const
{
  // Split at the dash lines: the header, then the stages.
  vector<size_t> cuts;
  cuts.push_back(begin);
  for (size_t i = begin; i < end; i++)
    if (isSeparator(lines[i], '-'))
      cuts.push_back(i);
  cuts.push_back(end);

  string headerYear;
  bool ok = TournamentDB::parseHeader(lines, cuts[0], cuts[1],
    tournament, headerYear);

  if (cuts.size() == 2)
  {
    reportError(begin + 1, "Tournament has no stages");
    return false;
  }

  for (size_t c = 1; c + 1 < cuts.size(); c++)
  {
    Stage stage;
    if (! TournamentDB::parseStage(lines, cuts[c] + 1, cuts[c+1],
        stage, numBBO))
      ok = false;
    tournament.stages.push_back(move(stage));
  }

  if (! ok)
    return false;

  // The tournament starts with its first stage and ends with its last
  // one unless the header says.
  if (tournament.dateStart.empty())
  {
    for (const auto& stage: tournament.stages)
      if (tournament.dateStart.empty() ||
          stage.dateStart < tournament.dateStart)
        tournament.dateStart = stage.dateStart;
  }

  if (tournament.dateEnd.empty())
  {
    for (const auto& stage: tournament.stages)
      if (stage.dateEnd > tournament.dateEnd)
        tournament.dateEnd = stage.dateEnd;
  }

  // The stages alone, ignoring the header.
  for (const auto& stage: tournament.stages)
  {
    if (tournament.stagesStart.empty() ||
        stage.dateStart < tournament.stagesStart)
      tournament.stagesStart = stage.dateStart;
    if (stage.dateEnd > tournament.stagesEnd)
      tournament.stagesEnd = stage.dateEnd;
  }

  return TournamentDB::setYear(tournament, headerYear);
}


bool TournamentDB::setYear(
  Tournament& tournament,
  const string& headerYear) const
{
  if (! headerYear.empty())
  {
    // The stages, if they have a year, must agree.
    for (const auto& stage: tournament.stages)
    {
      if (! stage.year.empty() && stage.year != headerYear)
      {
        reportError(tournament.lineNo, "Stage year " + stage.year +
          " differs from tournament year " + headerYear);
        return false;
      }
    }
    tournament.year = headerYear;
    return true;
  }

  // Otherwise the stages may give the year, and there may be two
  // consecutive ones for a season.
  size_t numStageYears = 0;
  unsigned ymin = 0, ymax = 0;
  for (const auto& stage: tournament.stages)
  {
    if (stage.year.empty())
      continue;

    unsigned y;
    if (! parseUnsigned(stage.year, y))
    {
      reportError(tournament.lineNo, "Stage year " + stage.year +
        " is not a plain year (" + tournament.name + ")");
      return false;
    }

    numStageYears++;
    if (ymin == 0 || y < ymin)
      ymin = y;
    if (y > ymax)
      ymax = y;
  }

  if (numStageYears == 0)
  {
    // With no YEAR at all, the tournament must span New Year.
    const unsigned ys = tournament.dateStart.year();
    const unsigned ye = tournament.dateEnd.year();
    if (ye != ys + 1)
    {
      reportError(tournament.lineNo,
        "No YEAR, and DATE_START " + tournament.dateStart.str() +
        " and DATE_END " + tournament.dateEnd.str() +
        " are not in consecutive years (" + tournament.name + ")");
      return false;
    }
    ymin = ys;
    ymax = ye;
  }
  else if (numStageYears < tournament.stages.size())
  {
    reportError(tournament.lineNo,
      "No YEAR in the tournament, and only in some of its stages (" +
      tournament.name + ")");
    return false;
  }

  if (ymax == ymin)
    tournament.year = to_string(ymin);
  else if (ymax == ymin + 1)
  {
    // 2012-13, but 1999-2000.
    const string ys = to_string(ymax);
    tournament.year = to_string(ymin) + "-" +
      (ymin / 100 == ymax / 100 ? ys.substr(2) : ys);
  }
  else
  {
    reportError(tournament.lineNo, "Stage years " + to_string(ymin) +
      " to " + to_string(ymax) + " are more than a season (" +
      tournament.name + ")");
    return false;
  }

  return true;
}


// Sort keys for tournaments that start and end on the same dates.
// AGE: Open, Seniors, Juniors, then Uxx by xx (U16 before U21), then
// anything else alphabetically.

static pair<unsigned, string> ageRank(const string& age)
{
  if (age == "Open")
    return {0, ""};
  if (age == "Seniors")
    return {1, ""};
  if (age == "Juniors")
    return {2, ""};

  unsigned u;
  if (age.size() > 1 && age[0] == 'U' && parseUnsigned(age.substr(1), u))
    return {100 + u, ""};

  return {UINT_MAX, age};
}


// GENDER: Open, Men, Women, then anything else alphabetically.

static pair<unsigned, string> genderRank(const string& gender)
{
  if (gender == "Open")
    return {0, ""};
  if (gender == "Men")
    return {1, ""};
  if (gender == "Women")
    return {2, ""};

  return {3, gender};
}


static bool overlap(
  const Tournament& t1,
  const Tournament& t2)
{
  // The tightest intervals covering the stages.
  return t1.stagesStart <= t2.stagesEnd && t2.stagesStart <= t1.stagesEnd;
}


unsigned TournamentDB::assignLetters(vector<Tournament>& list) const
{
  // Tournaments with the same name and year get A, B, ... in the order
  // of DATE_START, then DATE_END, AGE, GENDER and CITY.  Tournaments
  // with the same AGE, GENDER and CITY must not overlap in time.
  map<pair<string, string>, vector<size_t>> groups;
  for (size_t i = 0; i < list.size(); i++)
    groups[{list[i].name, list[i].year}].push_back(i);

  unsigned numErrors = 0;

  for (auto& [key, group]: groups)
  {
    if (group.size() == 1)
      continue;

    if (group.size() > 26)
    {
      reportError(list[group[0]].lineNo, "More than 26 tournaments " +
        key.first + " in " + key.second);
      numErrors++;
      continue;
    }

    stable_sort(group.begin(), group.end(), [&list](size_t a, size_t b)
    {
      const Tournament& ta = list[a];
      const Tournament& tb = list[b];
      if (ta.dateStart != tb.dateStart)
        return ta.dateStart < tb.dateStart;
      if (ta.dateEnd != tb.dateEnd)
        return ta.dateEnd < tb.dateEnd;

      const auto ra = ageRank(ta.age), rb = ageRank(tb.age);
      if (ra != rb)
        return ra < rb;
      const auto ga = genderRank(ta.gender), gb = genderRank(tb.gender);
      if (ga != gb)
        return ga < gb;
      return ta.city < tb.city;
    });

    for (size_t g = 0; g < group.size(); g++)
    {
      Tournament& t = list[group[g]];

      // Tournaments with the same AGE, GENDER and CITY must not overlap
      // in time.
      for (size_t h = 0; h < g; h++)
      {
        const Tournament& prev = list[group[h]];
        if (t.age == prev.age && t.gender == prev.gender &&
            t.city == prev.city && overlap(t, prev))
        {
          reportError(t.lineNo, "Stages " + t.stagesStart.str() + " to " +
            t.stagesEnd.str() + " overlap " + prev.stagesStart.str() +
            " to " + prev.stagesEnd.str() + " at line " + to_string(prev.lineNo) +
            " with the same AGE " + t.age + ", GENDER " + t.gender +
            " and CITY '" + t.city + "'" +
            " (" + t.name + " " + t.year + ")");
          numErrors++;
        }
      }

      t.year += static_cast<char>('A' + g);
    }
  }

  return numErrors;
}


unsigned TournamentDB::addBBOs(const Tournament& tournament)
{
  unsigned numErrors = 0;

  for (size_t s = 0; s < tournament.stages.size(); s++)
  {
    const Stage& stage = tournament.stages[s];
    for (const auto& bbono: stage.bbonos)
    {
      const auto [it, inserted] =
        bbos.emplace(bbono, BBOEntry{&tournament, s, stage.stage});

      if (! inserted)
      {
        const Tournament * other = it->second.tournament;
        reportError(tournament.lineNo, "BBONO " + bbono +
          " is also in " + other->name + " " + other->year +
          " (line " + to_string(other->lineNo) + ")");
        numErrors++;
      }
    }
  }

  return numErrors;
}


bool TournamentDB::readSkips(const string& fname)
{
  string buffer;
  if (! readFile(fname, buffer))
  {
    cerr << "Cannot read skips file " << fname << "\n";
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  vector<string_view> words;
  bool ok = true;
  for (size_t i = 0; i < lines.size(); i++)
  {
    splitWords(lines[i], words);
    for (const auto& word: words)
    {
      if (! isDigits(word))
      {
        cerr << "Skips file, line " << i + 1 << ": Bad BBO number '" <<
          word << "'\n";
        ok = false;
      }
      else if (! skips.insert(string(word)).second)
      {
        cerr << "Skips file, line " << i + 1 << ": BBO number " <<
          word << " repeated\n";
        ok = false;
      }
    }
  }

  return ok;
}


bool TournamentDB::readResults(const Options& options)
{
  if (! options.fileResults.setFlag)
    return false;

  unsigned numErrors = 0;
  if (options.fileSkips.setFlag && ! TournamentDB::readSkips(
      options.fileSkips.name))
    numErrors++;

  string buffer;
  if (! readFile(options.fileResults.name, buffer))
  {
    cerr << "Cannot read tournament file " <<
      options.fileResults.name << "\n";
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  vector<Tournament> list;
  size_t numBBO = 0;
  unsigned numMatches = 0;
  bool haveSummary = false;

  // Tournaments end in a line of '='.
  size_t begin = 0;
  while (begin < lines.size())
  {
    size_t end = begin;
    while (end < lines.size() && ! isSeparator(lines[end], '='))
      end++;

    // The first non-empty line says whether this is a tournament
    // or the summary at the end.
    size_t first = begin;
    while (first < end && lines[first].empty())
      first++;

    if (first < end)
    {
      string_view tag, value;
      splitOnce(lines[first], ' ', tag, value);

      if (HEADER_TAGS.count(tag))
      {
        Tournament tournament;
        if (! TournamentDB::parseTournament(lines, begin, end,
            tournament, numBBO))
          numErrors++;
        else if (any_of(tournament.stages.begin(), tournament.stages.end(),
            [](const Stage& stage) { return ! stage.bbonos.empty(); }))
          list.push_back(move(tournament));
        // Otherwise all its BBO numbers were skipped, so it is left out.
      }
      else
      {
        // The summary.  Only the total is checked.
        const string_view key = "Number of matches";
        for (size_t i = first; i < end; i++)
        {
          if (lines[i].substr(0, key.size()) == key &&
              parseUnsigned(trimmed(string(lines[i].substr(key.size()))),
                numMatches))
            haveSummary = true;
        }
        break;
      }
    }

    begin = end + 1;
  }

  numErrors += TournamentDB::assignLetters(list);

  for (auto& tournament: list)
  {
    auto& byYear = tournaments[tournament.name];
    const string year = tournament.year;
    const auto [it, inserted] = byYear.emplace(year, move(tournament));
    if (! inserted)
    {
      reportError(it->second.lineNo, "Tournament " + it->first +
        " " + year + " appears twice");
      numErrors++;
      continue;
    }

    numTournaments++;
    numErrors += TournamentDB::addBBOs(it->second);
  }

  if (haveSummary && numMatches != numBBO)
  {
    cerr << "Tournament file: summary says " << numMatches <<
      " matches, but there are " << numBBO << " BBONO entries\n";
    numErrors++;
  }

  vector<string> unused;
  for (const auto& bbono: skips)
    if (skipsSeen.count(bbono) == 0)
      unused.push_back(bbono);

  sort(unused.begin(), unused.end(), [](const string& a, const string& b)
  {
    return a.size() != b.size() ? a.size() < b.size() : a < b;
  });

  for (const auto& bbono: unused)
  {
    cerr << "Skips file: BBO number " << bbono <<
      " is not in the tournament file\n";
    numErrors++;
  }

  return numErrors == 0;
}
