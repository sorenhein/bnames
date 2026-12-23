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
  const unsigned ebl,
  bool& old) const
{
  old = false;
  auto it = players.find(ebl);
  if (it != players.end())
    return &it->second;

  const auto pit = deprecated.find(ebl);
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
  for (const auto& [ebl, player]: players)
  {
    for (const unsigned old: player.eblOld())
    {
      if (players.count(old))
        errors.report("EBL_DEPRECATED " + to_string(old) + " of EBL " +
          to_string(ebl) + " is also a player");
      else if (! deprecated.emplace(old, ebl).second)
        errors.report("EBL_DEPRECATED " + to_string(old) + " of EBL " +
          to_string(ebl) + " is also one of EBL " +
          to_string(deprecated[old]));
    }
  }
}


bool PlayerDB::processBlock(
  const vector<string_view>& lines,
  const size_t firstLineNo)
{
  Player player;
  if (! player.read(lines, firstLineNo, *countries, errors))
    return false;

  const unsigned ebl = player.ebl();
  if (! players.emplace(ebl, move(player)).second)
  {
    errors.report(firstLineNo, "Duplicate EBL number", lines[0]);
    return false;
  }
  return true;
}


bool PlayerDB::readEBL(
  const Options& options,
  const TagCodes& countryCodes)
{
  if (! options.fileEBL.setFlag)
    return false;

  errors = FileErrors("EBL file");

  string buffer;
  if (! readFile(options.fileEBL.name, buffer))
  {
    errors.report("Cannot read " + options.fileEBL.name);
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  // Blocks are separated by empty lines.
  vector<pair<size_t, size_t>> paras;
  splitParagraphs(lines, 0, lines.size(), paras);

  countries = &countryCodes;

  vector<string_view> block;
  for (const auto& [begin, end]: paras)
  {
    block.assign(lines.begin() + begin, lines.begin() + end);
    PlayerDB::processBlock(block, begin + 1);
  }

  countries = nullptr;
  PlayerDB::indexDeprecated();
  return errors.count() == 0;
}
