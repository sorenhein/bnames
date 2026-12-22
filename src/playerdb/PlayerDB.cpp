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


const unordered_map<string_view, PlayerDB::TagParser> PlayerDB::tagParsers =
{
  {"NAME", &PlayerDB::parseName},
  {"NAME_PREFERRED", &PlayerDB::parseNamePreferred},
  {"NAME_DEPRECATED", &PlayerDB::parseNameDeprecated},
  {"COUNTRY", &PlayerDB::parseCountry},
  {"COUNTRY_DEPRECATED", &PlayerDB::parseCountryDeprecated},
  {"EBL", &PlayerDB::parseEBL},
  {"WBF", &PlayerDB::parseWBF},
  {"WBF_DEPRECATED", &PlayerDB::parseWBFDeprecated},
  {"GENDER", &PlayerDB::parseGender},
  {"BIRTH_EXACT", &PlayerDB::parseBirth},
  {"DEATH_EXACT", &PlayerDB::parseDeath},
  {"TOURNAMENT", &PlayerDB::parseTournament}
};


// The tags are those with a parser.

template<class ParserMap>
static const TagRules& playerRules(const ParserMap& parsers)
{
  static const TagRules rules = [&parsers]()
  {
    TagRules r;
    r.what = "player";
    for (const auto& [tag, parser]: parsers)
      r.known.insert(tag);
    r.repeatable = {"NAME_DEPRECATED", "COUNTRY_DEPRECATED", "TOURNAMENT"};
    r.mandatory = {"NAME", "COUNTRY", "EBL", "GENDER"};
    return r;
  }();
  return rules;
}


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


bool PlayerDB::setName(
  const TagLine& tl,
  PlayerName& name) const
{
  string error;
  if (! name.parse(tl.value, error))
  {
    errors.report(tl.lineNo, error, tl.text);
    return false;
  }
  return true;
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


bool PlayerDB::parseName(
  const TagLine& tl,
  Player& player) const
{
  return PlayerDB::setName(tl, player.name);
}


bool PlayerDB::parseNamePreferred(
  const TagLine& tl,
  Player& player) const
{
  return PlayerDB::setName(tl, player.namePreferred);
}


bool PlayerDB::parseNameDeprecated(
  const TagLine& tl,
  Player& player) const
{
  PlayerName name;
  if (! PlayerDB::setName(tl, name))
    return false;
  player.namesDeprecated.push_back(move(name));
  return true;
}


bool PlayerDB::countryCode(
  const TagLine& tl,
  string& code) const
{
  // Countries are written by display name (or alias) and stored as
  // their code.
  code = countries->codeInFields({"display", "aliases"}, string(tl.value));
  if (code.empty())
  {
    errors.report(tl.lineNo, "Unknown country", tl.text);
    return false;
  }
  return true;
}


bool PlayerDB::parseCountry(
  const TagLine& tl,
  Player& player) const
{
  return PlayerDB::countryCode(tl, player.country);
}


bool PlayerDB::parseCountryDeprecated(
  const TagLine& tl,
  Player& player) const
{
  string code;
  if (! PlayerDB::countryCode(tl, code))
    return false;
  player.countriesDeprecated.push_back(move(code));
  return true;
}


bool PlayerDB::parseEBL(
  const TagLine& tl,
  Player& player) const
{
  if (! parseUnsigned(tl.value, player.ebl))
  {
    errors.report(tl.lineNo, "Bad EBL number", tl.text);
    return false;
  }
  return true;
}


bool PlayerDB::setWBF(
  const TagLine& tl,
  WBFNumber& wbf) const
{
  string error;
  if (! wbf.set(tl.value, *countries, error))
  {
    errors.report(tl.lineNo, error, tl.text);
    return false;
  }
  return true;
}


bool PlayerDB::parseWBF(
  const TagLine& tl,
  Player& player) const
{
  return PlayerDB::setWBF(tl, player.wbf);
}


bool PlayerDB::parseWBFDeprecated(
  const TagLine& tl,
  Player& player) const
{
  return PlayerDB::setWBF(tl, player.wbfDeprecated);
}


bool PlayerDB::parseGender(
  const TagLine& tl,
  Player& player) const
{
  if (! player.gender.set(tl.value))
  {
    errors.report(tl.lineNo, "Bad gender", tl.text);
    return false;
  }
  return true;
}


bool PlayerDB::parseBirth(
  const TagLine& tl,
  Player& player) const
{
  if (! parseYear(tl.value, player.birth))
  {
    errors.report(tl.lineNo, "Bad birth year", tl.text);
    return false;
  }
  return true;
}


bool PlayerDB::parseDeath(
  const TagLine& tl,
  Player& player) const
{
  if (! parseYear(tl.value, player.death))
  {
    errors.report(tl.lineNo, "Bad death year", tl.text);
    return false;
  }
  return true;
}


bool PlayerDB::parseTournament(
  const TagLine& tl,
  Player& player) const
{
  // Format: id|year|partner.  Only the year is kept, as the
  // range of active years.
  const size_t p1 = tl.value.find('|');
  const size_t p2 = (p1 == string_view::npos ?
    string_view::npos : tl.value.find('|', p1 + 1));

  unsigned year;
  if (p2 == string_view::npos ||
      ! parseYear(tl.value.substr(p1 + 1, p2 - p1 - 1), year))
  {
    errors.report(tl.lineNo, "Bad tournament", tl.text);
    return false;
  }

  if (player.activeFrom == 0 || year < player.activeFrom)
    player.activeFrom = year;
  if (year > player.activeTo)
    player.activeTo = year;
  return true;
}


bool PlayerDB::parsePlayer(
  const vector<string_view>& lines,
  const size_t firstLineNo,
  Player& player) const
{
  vector<TagLine> tagLines;
  bool ok = readTags(lines, 0, lines.size(), firstLineNo,
    playerRules(tagParsers), errors, tagLines);

  for (const auto& tl: tagLines)
  {
    const auto it = tagParsers.find(tl.tag);
    if (! (this->*(it->second))(tl, player))
      ok = false;
  }

  return ok;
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

  it->second.eblDeprecated.push_back(eblOld);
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
  if (! PlayerDB::parsePlayer(lines, firstLineNo, player))
    return false;

  const unsigned ebl = player.ebl;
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
