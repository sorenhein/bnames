/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <sstream>

#include "NationalDB.h"
#include "../files/CountryFiles.h"
#include "../util/utils.h"
#include "../util/Report.h"


namespace
{
  // The fields of players.txt that are understood so far.  Each
  // country's fields.txt is fixed to these names as it is read.
  const vector<string> PLAYER_FIELDS =
  {
    "ID", "ID_alt", "rank", "index", "Last", "First", "Title", "Gender",
    "clubs",
    "BBO", "strength_title", "MPcurrent", "rating", "average"
  };

  // The fields that are strength measures, ranked after reading.
  const vector<string> STRENGTH_FIELDS =
  {
    "MPcurrent", "rating", "average"
  };

  // The form of an ID for finding it: letters, maybe a '-', and
  // digits become the letters and the digits without leading zeros,
  // so that WB005399, WB5399 and WB-0005399 are the same ID (India's
  // regional numbers).  All digits lose their leading zeros, as in
  // NBONumber.  Other IDs are kept as they are.
  string idKey(const string& id)
  {
    size_t p = 0;
    while (p < id.size() && isupper(static_cast<unsigned char>(id[p])))
      p++;
    const size_t letters = p;
    if (p < id.size() && id[p] == '-' && letters > 0)
      p++;
    const size_t digits = p;
    while (p < id.size() && isdigit(static_cast<unsigned char>(id[p])))
      p++;
    if (p != id.size() || p == digits)
      return id;

    size_t z = digits;
    while (z + 1 < id.size() && id[z] == '0')
      z++;
    return id.substr(0, letters) + id.substr(z);
  }


  // Splits at each '|', keeping empty fields and spaces.
  void splitBars(
    const string_view line,
    vector<string_view>& fields)
  {
    fields.clear();
    size_t start = 0;
    while (true)
    {
      const size_t p = line.find('|', start);
      if (p == string_view::npos)
      {
        fields.push_back(line.substr(start));
        return;
      }
      fields.push_back(line.substr(start, p - start));
      start = p + 1;
    }
  }

  // Digits with an optional decimal part, e.g. 8.39 or 0.00.
  bool parseAmount(
    const string_view s,
    double& value)
  {
    if (s.empty() || s.front() == '.' || s.back() == '.')
      return false;
    bool dot = false;
    for (const char c: s)
    {
      if (c == '.')
      {
        if (dot)
          return false;
        dot = true;
      }
      else if (c < '0' || c > '9')
        return false;
    }
    const auto res = from_chars(s.data(), s.data() + s.size(), value);
    return res.ec == errc() && res.ptr == s.data() + s.size();
  }
}


const string& NationalPlayer::id() const
{
  return playerID;
}


const PlayerName& NationalPlayer::name() const
{
  return playerName;
}


const PlayerGender& NationalPlayer::gender() const
{
  return playerGender;
}


const vector<string>& NationalPlayer::clubs() const
{
  return playerClubs;
}


const vector<string>& NationalPlayer::bbo() const
{
  return playerBBO;
}


const string& NationalPlayer::strengthTitle() const
{
  return playerStrengthTitle;
}


const PlayerStrength& NationalPlayer::strength() const
{
  return playerStrength;
}


unsigned NationalPlayer::rank() const
{
  return playerRank;
}


unsigned NationalPlayer::index() const
{
  return playerIndex;
}


size_t NationalPlayer::lineNo() const
{
  return playerLineNo;
}


bool NationalDB::knownField(const string& name)
{
  return std::find(PLAYER_FIELDS.begin(), PLAYER_FIELDS.end(), name) !=
    PLAYER_FIELDS.end();
}


void NationalDB::note(
  const string& file,
  const size_t lineNo,
  const string& kind,
  const string& detail,
  const string_view line)
{
  irregularities.push_back({file, lineNo, kind, detail, string(line)});
}


bool NationalDB::readTable(
  const string& dir,
  const string& file,
  const CountryFields& fields)
{
  FileErrors errors(dirName + "/" + file);
  const auto * specs = fields.fields(file);
  if (! specs || specs->size() < 1)
  {
    FileErrors ferr(dirName + "/fields.txt");
    ferr.report("No section for " + file);
    numErrors++;
    return false;
  }

  string buffer;
  if (! readFile(dir + "/" + file, buffer))
  {
    errors.report("Cannot read the file");
    numErrors++;
    return false;
  }

  RefTable& table = tables[file];
  table.fields = *specs;

  vector<string_view> lines, values;
  splitLines(buffer, lines);
  for (size_t i = 0; i < lines.size(); i++)
  {
    if (lines[i].empty())
      continue;
    splitBars(lines[i], values);
    if (values.size() != specs->size())
    {
      note(file, i + 1, "Wrong number of fields",
        to_string(values.size()) + " instead of " +
        to_string(specs->size()), lines[i]);
      continue;
    }

    vector<string> rest(values.begin() + 1, values.end());
    if (! table.rows.emplace(string(values[0]), move(rest)).second)
    {
      note(file, i + 1, "Duplicate key", string(values[0]), lines[i]);
    }
  }
  return true;
}


bool NationalDB::readPlayer(
  const vector<FieldSpec>& specs,
  const vector<string_view>& values,
  NationalPlayer& player,
  const string_view line)
{
  const size_t lineNo = player.playerLineNo;
  bool ok = true;
  string_view first, last, title;
  bool haveName = false;

  for (size_t f = 0; f < specs.size(); f++)
  {
    const FieldSpec& spec = specs[f];
    const string_view value = values[f];

    if (spec.ignore)
      continue;
    else if (spec.name == "ID")
    {
      if (value.empty())
      {
        note("players.txt", lineNo, "No ID", "", line);
        ok = false;
      }
      player.playerID = string(value);
    }
    else if (spec.name == "ID_alt")
      player.playerIDAlt = string(value);
    else if (spec.name == "rank" || spec.name == "index")
    {
      unsigned r;
      if (! parseUnsigned(value, r) || r == 0)
      {
        note("players.txt", lineNo, "Bad " + spec.name, string(value),
          line);
        ok = false;
        continue;
      }
      (spec.name == "rank" ? player.playerRank : player.playerIndex) = r;
    }
    else if (spec.name == "Last")
    {
      last = value;
      haveName = true;
    }
    else if (spec.name == "First")
    {
      first = value;
      haveName = true;
    }
    else if (spec.name == "Title")
      title = value;
    else if (spec.name == "Gender")
    {
      if (! player.playerGender.set(value))
      {
        note("players.txt", lineNo, "Bad gender", string(value), line);
        ok = false;
      }
    }
    else if (spec.name == "clubs")
    {
      if (value.empty())
        continue;
      vector<string> keys;
      splitTrimmed(string(value), ",", keys);
      const auto tit = tables.find(spec.file);
      for (auto& key: keys)
      {
        if (tit != tables.end() && ! tit->second.rows.count(key))
        {
          note("players.txt", lineNo, "Club not in " + spec.file, key,
            line);
          ok = false;
        }
        player.playerClubs.push_back(move(key));
      }
    }
    else if (spec.name == "BBO")
    {
      if (value.empty())
        continue;
      vector<string> handles;
      splitTrimmed(string(value), "/", handles);
      for (auto& handle: handles)
      {
        if (handle.empty())
        {
          note("players.txt", lineNo, "Empty BBO handle", "", line);
          ok = false;
        }
        else
          player.playerBBO.push_back(move(handle));
      }
    }
    else if (spec.name == "strength_title")
      player.playerStrengthTitle = string(value);
    else if (spec.name == "MPcurrent" || spec.name == "rating" ||
        spec.name == "average")
    {
      // An empty value is no value (a player without points).
      double amount;
      if (value.empty())
        continue;
      if (! parseAmount(value, amount))
      {
        note("players.txt", lineNo, "Bad " + spec.name, string(value),
          line);
        ok = false;
        continue;
      }
      player.playerStrength.add(country, spec.name, spec.year, amount);
    }
  }

  if (haveName)
  {
    string error;
    if (! player.playerName.parseSplit(first, last, title, error))
    {
      // "Bad given name 'HAns'": the kind, then the word.
      const size_t q = error.find(" '");
      note("players.txt", lineNo, error.substr(0, q),
        q == string::npos ? "" : error.substr(q + 1), line);
      ok = false;
    }
  }

  return ok;
}


bool NationalDB::checkFields(
  const vector<FieldSpec>& specs,
  const CountryFields& fields,
  const string& dir,
  FileErrors& ferr)
{
  bool ok = true;
  for (const auto& spec: specs)
  {
    if (spec.ignore)
      continue;
    else if (! NationalDB::knownField(spec.name))
    {
      ferr.report(spec.lineNo, "Unknown field " + spec.name);
      ok = false;
    }

    else if (! spec.file.empty() && ! tables.count(spec.file))
      NationalDB::readTable(dir, spec.file, fields);
  }
  return ok;
}


bool NationalDB::readPlayers(
  const string& fname,
  const vector<FieldSpec>& specs)
{
  FileErrors errors(dirName + "/players.txt");
  string buffer;
  if (! readFile(fname, buffer))
  {
    errors.report("Cannot read the file");
    return false;
  }

  vector<string_view> lines, values;
  splitLines(buffer, lines);

  for (size_t i = 0; i < lines.size(); i++)
  {
    if (lines[i].empty())
      continue;

    splitBars(lines[i], values);
    if (values.size() != specs.size())
    {
      note("players.txt", i + 1, "Wrong number of fields",
        to_string(values.size()) + " instead of " +
        to_string(specs.size()), lines[i]);
      continue;
    }

    NationalPlayer player;
    player.playerLineNo = i + 1;
    NationalDB::readPlayer(specs, values, player, lines[i]);

    if (! player.playerID.empty() && byID.count(idKey(player.playerID)))
    {
      note("players.txt", i + 1, "Duplicate ID", player.playerID,
        lines[i]);
      continue;
    }
    if (! player.playerIDAlt.empty() &&
        (byID.count(idKey(player.playerIDAlt)) ||
         idKey(player.playerIDAlt) == idKey(player.playerID)))
    {
      note("players.txt", i + 1, "Duplicate ID", player.playerIDAlt,
        lines[i]);
      player.playerIDAlt.clear();
    }
    if (player.playerRank && byRank.count(player.playerRank))
    {
      note("players.txt", i + 1, "Duplicate rank",
        to_string(player.playerRank), lines[i]);
      continue;
    }
    if (player.playerIndex && byIndex.count(player.playerIndex))
    {
      note("players.txt", i + 1, "Duplicate index",
        to_string(player.playerIndex), lines[i]);
      continue;
    }

    // BBO handles are not case-sensitive.  A shared one is noted, but
    // the player is kept.
    for (const auto& handle: player.playerBBO)
    {
      string key = handle;
      for (char& c: key)
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
      if (! byBBO.emplace(key, playerList.size()).second)
        note("players.txt", i + 1, "Duplicate BBO handle", handle,
          lines[i]);
    }

    if (! player.playerID.empty())
      byID.emplace(idKey(player.playerID), playerList.size());
    if (! player.playerIDAlt.empty())
      byID.emplace(idKey(player.playerIDAlt), playerList.size());
    if (player.playerRank)
      byRank.emplace(player.playerRank, playerList.size());
    if (player.playerIndex)
      byIndex.emplace(player.playerIndex, playerList.size());
    playerList.push_back(move(player));
  }
  return true;
}


void NationalDB::rankAll(const vector<FieldSpec>& specs)
{
  vector<PlayerStrength *> strengths;
  for (auto& p: playerList)
    strengths.push_back(&p.playerStrength);
  for (const auto& spec: specs)
    if (std::find(STRENGTH_FIELDS.begin(), STRENGTH_FIELDS.end(),
        spec.name) != STRENGTH_FIELDS.end())
      rankStrengths(strengths, country, spec.name, spec.year);
}


bool NationalDB::read(
  const CountryTask& task,
  const string& countryCode)
{
  country = countryCode;
  dirName = toUtf8(task.dirCountry);
  playerList.clear();
  byID.clear();
  byRank.clear();
  byIndex.clear();
  byBBO.clear();
  tables.clear();
  numErrors = 0;
  irregularities.clear();

  FileErrors ferr(dirName + "/fields.txt");
  CountryFields fields;
  if (! fields.read(toUtf8(task.fileFields), ferr))
    numErrors += ferr.count();

  const auto * specs = fields.fields("players.txt");
  if (! specs)
  {
    ferr.report("No section for players.txt");
    return false;
  }

  // The fields must be known, and the files they refer to are read.
  if (! NationalDB::checkFields(*specs, fields,
      toUtf8(task.filePlayers.parent_path()), ferr))
  {
    numErrors++;
    return false;
  }

  if (! NationalDB::readPlayers(toUtf8(task.filePlayers), *specs))
  {
    numErrors++;
    return false;
  }

  // The strength measures on common scales.
  NationalDB::rankAll(*specs);

  return numErrors == 0;
}


size_t NationalDB::size() const
{
  return playerList.size();
}


const vector<NationalPlayer>& NationalDB::players() const
{
  return playerList;
}


const NationalPlayer * NationalDB::find(const string& id) const
{
  const auto it = byID.find(idKey(id));
  return it == byID.end() ? nullptr : &playerList[it->second];
}


const NationalPlayer * NationalDB::findIndex(const unsigned index) const
{
  const auto it = byIndex.find(index);
  return it == byIndex.end() ? nullptr : &playerList[it->second];
}


const NationalPlayer * NationalDB::findRank(const unsigned rank) const
{
  const auto it = byRank.find(rank);
  return it == byRank.end() ? nullptr : &playerList[it->second];
}


unsigned NationalDB::errorCount() const
{
  return numErrors;
}


size_t NationalDB::irregularCount() const
{
  return irregularities.size();
}


bool NationalDB::writeIrregular(const string& fname) const
{
  ofstream out(fname);
  if (! out)
    return false;

  map<string, vector<const Irregularity *>> byKind;
  for (const auto& irr: irregularities)
    byKind[irr.kind].push_back(&irr);

  vector<pair<string, vector<const Irregularity *>>> kinds(
    byKind.begin(), byKind.end());
  stable_sort(kinds.begin(), kinds.end(), [](const auto& a, const auto& b)
  {
    return a.second.size() > b.second.size();
  });

  writeReportHead(out, "Lines of " + dirName + " that could not be "
    "read as they are, by kind.",
    "Each line: file:line | detail | the line");
  out << "\n" << irregularities.size() << " irregularities\n";

  for (const auto& [kind, list]: kinds)
  {
    writeReportSection(out, kind, list.size());
    for (const Irregularity * irr: list)
      out << irr->file << ":" << irr->lineNo << " | " << irr->detail <<
        " | " << irr->line << "\n";
  }
  return static_cast<bool>(out);
}


string NationalDB::summary() const
{
  size_t named = 0, withClubs = 0, withBBO = 0, numBBO = 0;
  map<string, size_t> genders;
  map<string, size_t> titles;
  map<string, size_t> strengthTitles;
  map<string, size_t> ranked;
  map<string, double> maxValue;
  for (const auto& p: playerList)
  {
    if (! p.playerName.str().empty())
      named++;
    if (! p.playerName.getTitle().empty())
      titles[p.playerName.getTitle().str()]++;
    if (! p.playerClubs.empty())
      withClubs++;
    if (! p.playerStrengthTitle.empty())
      strengthTitles[p.playerStrengthTitle]++;
    if (! p.playerBBO.empty())
    {
      withBBO++;
      numBBO += p.playerBBO.size();
    }
    if (! p.playerGender.empty())
      genders[p.playerGender.str()]++;
    for (const auto& sp: p.playerStrength.points())
    {
      const string key = sp.measure + (sp.year ? " " +
        to_string(sp.year) : "");
      if (sp.ranked)
        ranked[key]++;
      maxValue[key] = max(maxValue[key], sp.value);
    }
  }

  ostringstream ss;
  ss << dirName << " (" << country << "): " << playerList.size() <<
    " players, " << named << " with a parsed name, " << withClubs <<
    " with clubs\n";
  for (const auto& [club, table]: tables)
    ss << "  " << club << ": " << table.rows.size() << " entries\n";
  if (! genders.empty())
  {
    ss << "  Genders:";
    for (const auto& [g, n]: genders)
      ss << " " << g << " " << n << ";";
    ss << "\n";
  }
  if (withBBO)
    ss << "  BBO handles: " << numBBO << " of " << withBBO <<
      " players\n";
  ss << "  Titles:";
  for (const auto& [t, n]: titles)
    ss << " " << t << " " << n << ";";
  ss << "\n";
  if (! strengthTitles.empty())
  {
    ss << "  Strength titles:";
    for (const auto& [t, n]: strengthTitles)
      ss << " " << t << " " << n << ";";
    ss << "\n";
  }
  for (const auto& [key, n]: ranked)
    ss << "  " << key << ": " << n << " ranked (non-zero), max " <<
      fixed << setprecision(2) << maxValue.at(key) << "\n";
  return ss.str();
}
