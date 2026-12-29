/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/


#include <iostream>

#include "PlayerDB.h"

#include "../control/Options.h"
#include "../tags/TagCodes.h"
#include "../util/FileErrors.h"
#include "../util/TagLines.h"
#include "../util/utils.h"


PlayerDB::PlayerDB()
{
  PlayerDB::reset();
}


void PlayerDB::reset()
{
  players.clear();
  deprecated.clear();
  newPlayers.clear();
}


size_t PlayerDB::size() const
{
  return players.size();
}


const unordered_map<unsigned, Player>& PlayerDB::list() const
{
  return players;
}


const Player * PlayerDB::find(
  const unsigned wbf,
  bool& old) const
{
  old = false;
  auto it = players.find(wbf);
  if (it != players.end())
    return &it->second;

  const auto pit = deprecated.find(wbf);
  if (pit == deprecated.end())
    return nullptr;

  it = players.find(pit->second);
  if (it == players.end())
    return nullptr;

  old = true;
  return &it->second;
}


void PlayerDB::indexDeprecated()
{
  for (const auto& [wbf, player]: players)
  {
    for (const unsigned old: player.wbfOld())
    {
      const string tag = player.wbfDeleted(old) ?
        "WBF_DELETED " : "WBF_DEPRECATED ";
      if (players.count(old))
        errors.report(tag + to_string(old) + " of WBF " +
          to_string(wbf) + " is also a player");
      else if (! deprecated.emplace(old, wbf).second)
        errors.report(tag + to_string(old) + " of WBF " +
          to_string(wbf) + " is also one of WBF " +
          to_string(deprecated[old]));
    }
  }
}


bool PlayerDB::processBlock(
  const vector<string_view>& lines,
  const size_t firstLineNo,
  const bool isNew)
{
  Player player;
  if (! player.read(lines, firstLineNo, *countries, errors))
    return false;

  const unsigned wbf = player.wbf();
  if (! players.emplace(wbf, move(player)).second)
  {
    errors.report(firstLineNo, "Duplicate WBF number", lines[0]);
    return false;
  }
  if (isNew)
    newPlayers.insert(wbf);
  return true;
}


bool PlayerDB::readFile(
  const string& fname,
  const string& label,
  const bool isNew)
{
  errors = FileErrors(label);

  string buffer;
  if (! ::readFile(fname, buffer))
  {
    errors.report("Cannot read " + fname);
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  // Blocks are separated by empty lines.
  vector<pair<size_t, size_t>> paras;
  splitParagraphs(lines, 0, lines.size(), paras);

  vector<string_view> block;
  for (const auto& [begin, end]: paras)
  {
    block.assign(lines.begin() + begin, lines.begin() + end);
    PlayerDB::processBlock(block, begin + 1, isNew);
  }
  return errors.count() == 0;
}


bool PlayerDB::readWBF(
  const Options& options,
  const TagCodes& countryCodes)
{
  if (! options.fileWBF.setFlag)
    return false;

  countries = &countryCodes;
  bool ok = PlayerDB::readFile(options.fileWBF.name, "WBF file", false);
  if (options.fileWBFNew.setFlag &&
      ! PlayerDB::readFile(options.fileWBFNew.name, "New WBF file", true))
    ok = false;
  countries = nullptr;

  errors = FileErrors("WBF file");
  PlayerDB::indexDeprecated();
  return ok && errors.count() == 0;
}


bool PlayerDB::hasNew() const
{
  return ! newPlayers.empty();
}


bool PlayerDB::isNew(const unsigned wbf) const
{
  return newPlayers.count(wbf) > 0;
}
