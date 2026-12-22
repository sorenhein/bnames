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
  preferred.clear();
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

  const auto pit = preferred.find(ebl);
  if (pit == preferred.end())
    return nullptr;

  it = players.find(pit->second);
  if (it == players.end())
    return nullptr;

  old = true;
  return &it->second;
}


bool PlayerDB::applyPreferred(
  const vector<string_view>& lines,
  const size_t firstLineNo)
{
  // EBL <old>
  // EBL_PREFERRED <new>
  string_view key0, value0, key1, value1;
  splitOnce(lines[0], ' ', key0, value0);
  splitOnce(lines[1], ' ', key1, value1);

  unsigned eblOld, eblNew;
  if (lines.size() != 2 ||
      ! parseUnsigned(value0, eblOld) ||
      ! parseUnsigned(value1, eblNew))
  {
    errors.report(firstLineNo, "Bad EBL_PREFERRED block", lines[0]);
    return false;
  }

  auto it = players.find(eblNew);
  if (it == players.end())
  {
    errors.report(firstLineNo + 1, "Preferred player not present",
      lines[1]);
    return false;
  }

  it->second.addOldEBL(eblOld);
  preferred[eblOld] = eblNew;
  return true;
}


bool PlayerDB::processBlock(
  const vector<string_view>& lines,
  const size_t firstLineNo)
{
  string_view key, value;
  splitOnce(lines[0], ' ', key, value);

  // Two-line blocks EBL / EBL_PREFERRED modify an existing player.
  if (key == "EBL" && lines.size() >= 2)
  {
    string_view key1, value1;
    splitOnce(lines[1], ' ', key1, value1);

    if (key1 == "EBL_PREFERRED")
      return PlayerDB::applyPreferred(lines, firstLineNo);
  }

  // Everything else is a player.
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
  return errors.count() == 0;
}
