/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "ResultsDB.h"
#include "../control/Options.h"
#include "../tags/TagCodes.h"
#include "../tournamentdb/TournamentYear.h"
#include "../util/FileErrors.h"
#include "../util/utils.h"

namespace fs = std::filesystem;


// The list that plain player numbers come from, by origin.
static const map<string, string> ORIGIN_CODES =
{
  {"WBF", "WBF"},
  {"Poland", "POL"},
  {"Germany", "DEU"}
};


string ResultName::str() const
{
  return code + " " + number + "|" + name + "|" + team;
}


bool ResultName::wbf(unsigned& value) const
{
  return (code == "WBF" || code == "EBL") && parseUnsigned(number, value);
}


string ResultNode::header() const
{
  return origin + "|" + tournament + "|" + year + "|" + stage;
}


// A player number: plain digits are in the origin's list, otherwise
// a country code may lead, as in NLD5000 or ITADVR014, or WBF or EBL
// for a WBF number (WBF12345, EBL12345, both with the code WBF).
static bool parseNumber(
  const string& field,
  const string& originCode,
  const TagCodes& countries,
  string& code,
  string& number)
{
  if (isDigits(field))
  {
    code = originCode;
    number = field;
    return true;
  }

  if (field.size() <= 3 ||
      ! all_of(field.begin(), field.begin() + 3,
        [](const char c) { return c >= 'A' && c <= 'Z'; }))
    return false;

  const string prefix = field.substr(0, 3);
  if (prefix == "WBF" || prefix == "EBL")
    code = "WBF";
  else if (countries.hasCode(prefix))
    code = prefix;
  else
    return false;

  number = field.substr(3);
  return true;
}


static vector<fs::path> sortedSubdirs(const fs::path& dir)
{
  vector<fs::path> subdirs;
  for (const auto& entry: fs::directory_iterator(dir))
    if (entry.is_directory())
      subdirs.push_back(entry.path());
  sort(subdirs.begin(), subdirs.end());
  return subdirs;
}


void ResultsDB::scanTree(
  const fs::path& dir,
  vector<fs::path>& stageDirs,
  string& signature)
{
  stageDirs.clear();
  for (const auto& origin: sortedSubdirs(dir))
    for (const auto& tournament: sortedSubdirs(origin))
      for (const auto& year: sortedSubdirs(tournament))
        for (const auto& stage: sortedSubdirs(year))
          stageDirs.push_back(stage);

  // FNV-1a over each stage directory and the size and time of its
  // names.txt, if any.
  uint64_t hash = 14695981039346656037ull;
  auto add = [&hash](const string& s)
  {
    for (const unsigned char c: s)
    {
      hash ^= c;
      hash *= 1099511628211ull;
    }
  };

  for (const auto& stage: stageDirs)
  {
    add(toUtf8(fs::relative(stage, dir)));
    const fs::path names = stage / "names.txt";
    if (fs::exists(names))
      add("|" + to_string(fs::file_size(names)) + "|" +
        to_string(fs::last_write_time(names).time_since_epoch().count()));
    add("\n");
  }

  ostringstream oss;
  oss << hex << setw(16) << setfill('0') << hash << dec << " " <<
    stageDirs.size();
  signature = oss.str();
}


bool ResultsDB::hasSignature(
  const string& fname,
  const string& signature)
{
  ifstream in(fname);
  string line;
  return in && getline(in, line) && line == "# TREE " + signature;
}


void ResultsDB::readNamesFile(
  const fs::path& file,
  const string& where,
  const string& originCode,
  const TagCodes& countries,
  ResultNode& node,
  FileErrors& errors)
{
  string buffer;
  if (! readFile(file.string(), buffer))
  {
    errors.report(where + ": Cannot read");
    return;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  for (size_t i = 0; i < lines.size(); i++)
  {
    if (lines[i].empty())
      continue;

    const string line(lines[i]);
    const string at = where + " line " + to_string(i + 1) + ": ";

    vector<string> parts;
    splitTrimmed(line, "|", parts);
    if (parts.size() < 2 || parts.size() > 3)
    {
      errors.report(at + "Expected number|name|team: '" + line + "'");
      continue;
    }

    ResultName rn;
    if (! parseNumber(parts[0], originCode, countries, rn.code, rn.number))
    {
      errors.report(at + "Bad player number: '" + line + "'");
      continue;
    }

    rn.name = parts[1];
    if (rn.name.empty())
    {
      errors.report(at + "Empty name: '" + line + "'");
      continue;
    }

    if (parts.size() == 3)
      rn.team = parts[2];

    node.names.push_back(move(rn));
  }
}


bool ResultsDB::readTree(
  const fs::path& dir,
  const vector<fs::path>& stageDirs,
  const TagCodes& countries,
  FileErrors& errors,
  FileErrors& warnings)
{
  const unsigned before = errors.count();
  set<string> badOrigins;

  for (const auto& stageDir: stageDirs)
  {
    const fs::path rel = fs::relative(stageDir, dir);
    vector<string> parts;
    for (const auto& p: rel)
      parts.push_back(toUtf8(p));

    ResultNode node{parts[0], parts[1], parts[2], parts[3], {}};
    const string where = toUtf8(rel / "names.txt");

    const auto it = ORIGIN_CODES.find(node.origin);
    if (it == ORIGIN_CODES.end())
    {
      if (badOrigins.insert(node.origin).second)
        errors.report("Unknown origin " + node.origin +
          " (no player number list for it)");
      continue;
    }

    TournamentYear year;
    if (! year.set(node.year))
    {
      errors.report(toUtf8(rel) + ": Bad year directory");
      continue;
    }

    const fs::path file = stageDir / "names.txt";
    if (! fs::exists(file))
    {
      warnings.report(toUtf8(rel) + ": No names.txt");
      continue;
    }

    ResultsDB::readNamesFile(file, where, it->second, countries, node,
      errors);
    numNames += node.names.size();
    nodes.push_back(move(node));
  }

  return errors.count() == before;
}


bool ResultsDB::readAllNames(
  const string& fname,
  FileErrors& errors)
{
  string buffer;
  if (! readFile(fname, buffer))
  {
    errors.report("Cannot read " + fname);
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  bool inNode = false;
  for (size_t i = 0; i < lines.size(); i++)
  {
    const string line(lines[i]);
    if (line.empty())
    {
      inNode = false;
      continue;
    }

    if (line.front() == '#')
      continue;

    vector<string> parts;
    splitTrimmed(line, "|", parts);

    if (! inNode)
    {
      if (parts.size() != 4)
      {
        errors.report(i + 1, "Expected origin|tournament|year|stage",
          line);
        return false;
      }
      nodes.push_back({parts[0], parts[1], parts[2], parts[3], {}});
      inNode = true;
      continue;
    }

    ResultName rn;
    string_view code, number;
    if (parts.size() == 3)
    {
      splitOnce(parts[0], ' ', code, number);
      rn = {code == "EBL" ? "WBF" : string(code), string(number),
        parts[1], parts[2]};
    }

    if (parts.size() != 3 || rn.code.empty() || rn.number.empty() ||
        rn.name.empty())
    {
      errors.report(i + 1, "Expected CODE number|name|team", line);
      return false;
    }

    nodes.back().names.push_back(move(rn));
    numNames++;
  }

  return true;
}


bool ResultsDB::writeAllNames(
  const string& fname,
  const string& signature) const
{
  ofstream out(fname);
  if (! out)
    return false;

  out << "# TREE " << signature << "\n";
  out << "# Made by names from the names.txt files under DIR_RESULTS.\n";
  out << "# Do not edit: it is rewritten when any of them changes.\n\n";

  for (const auto& node: nodes)
  {
    out << node.header() << "\n";
    for (const auto& rn: node.names)
      out << rn.str() << "\n";
    out << "\n";
  }

  return static_cast<bool>(out);
}


bool ResultsDB::read(
  const Options& options,
  const TagCodes& countries)
{
  nodes.clear();
  numNames = 0;
  fromTree = false;

  if (! options.dirResults.setFlag)
    return false;

  FileErrors errors("Results");
  FileErrors warnings("Results warning");

  const fs::path dir(options.dirResults.name);
  if (! fs::is_directory(dir))
  {
    errors.report("No directory " + options.dirResults.name);
    return false;
  }

  vector<fs::path> stageDirs;
  string signature;
  ResultsDB::scanTree(dir, stageDirs, signature);

  fromTree = true;
  if (options.fileAllNames.setFlag &&
      ResultsDB::hasSignature(options.fileAllNames.name, signature))
  {
    // If the file is damaged, start again from the tree.
    FileErrors allErrors("All names file");
    if (ResultsDB::readAllNames(options.fileAllNames.name, allErrors))
      fromTree = false;
    else
    {
      nodes.clear();
      numNames = 0;
    }
  }

  if (fromTree)
  {
    ResultsDB::readTree(dir, stageDirs, countries, errors, warnings);

    // Only a clean read is kept, so that errors show until fixed.
    if (errors.count() > 0)
    {
      if (options.fileAllNames.setFlag)
        cerr << "Not writing " << options.fileAllNames.name <<
          " because of the errors above\n";
    }
    else if (options.fileAllNames.setFlag &&
        ! ResultsDB::writeAllNames(options.fileAllNames.name, signature))
      errors.report("Cannot write " + options.fileAllNames.name);
  }

  return errors.count() == 0;
}


size_t ResultsDB::size() const
{
  return nodes.size();
}


size_t ResultsDB::sizeNames() const
{
  return numNames;
}


bool ResultsDB::readFromTree() const
{
  return fromTree;
}


const vector<ResultNode>& ResultsDB::list() const
{
  return nodes;
}
