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
}


size_t PlayerDB::size() const
{
  return players.size();
}


bool PlayerDB::parseName(
  const TagLine& tl,
  Player& player) const
{
  player.name = tl.value;
  return true;
}


bool PlayerDB::parseNamePreferred(
  const TagLine& tl,
  Player& player) const
{
  player.namePreferred = tl.value;
  return true;
}


bool PlayerDB::parseNameDeprecated(
  const TagLine& tl,
  Player& player) const
{
  player.namesDeprecated.emplace_back(tl.value);
  return true;
}


bool PlayerDB::countryCode(
  const TagLine& tl,
  string& code) const
{
  // Countries are written by display name and stored as their code.
  code = countries->code("display", string(tl.value));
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


bool PlayerDB::splitWBF(
  const TagLine& tl,
  string& nbo,
  string& memberNo) const
{
  const string_view value = tl.value;

  // Placeholder numbers such as EGY&500004 are dropped.
  if (value.find('&') != string_view::npos)
    return true;

  // A three-letter WBF code, then the member number: upper-case
  // letters, digits and '-', with at least one digit.
  // Examples: NED6630332, USAK076578, ITABRN123, CHI24882917-6.
  if (value.size() < 4)
  {
    errors.report(tl.lineNo, "WBF number too short", tl.text);
    return false;
  }

  const string_view prefix = value.substr(0, 3);
  const string_view member = value.substr(3);

  bool hasDigit = false;
  for (const char c: member)
  {
    if (c >= '0' && c <= '9')
      hasDigit = true;
    else if (! ((c >= 'A' && c <= 'Z') || c == '-'))
    {
      errors.report(tl.lineNo, "Bad WBF member number", tl.text);
      return false;
    }
  }

  if (! hasDigit)
  {
    errors.report(tl.lineNo, "WBF member number has no digits", tl.text);
    return false;
  }

  // The WBF code is stored as our own country code.
  nbo = countries->code("wbf", string(prefix));
  if (nbo.empty())
  {
    errors.report(tl.lineNo, "Unknown WBF country code", tl.text);
    return false;
  }

  // Leading zeros are dropped from all-digit member numbers
  // (NED0123 -> 123), but not otherwise (USAK076578, IRL00M170).
  // At least one digit is kept.
  if (isDigits(member))
  {
    const size_t firstNonZero = member.find_first_not_of('0');
    memberNo = (firstNonZero == string_view::npos ?
      "0" : member.substr(firstNonZero));
  }
  else
    memberNo = member;
  return true;
}


bool PlayerDB::parseWBF(
  const TagLine& tl,
  Player& player) const
{
  return PlayerDB::splitWBF(tl, player.nbo, player.nboMemberNo);
}


bool PlayerDB::parseWBFDeprecated(
  const TagLine& tl,
  Player& player) const
{
  return PlayerDB::splitWBF(tl,
    player.nboDeprecated, player.nboMemberNoDeprecated);
}


bool PlayerDB::parseGender(
  const TagLine& tl,
  Player& player) const
{
  if (tl.value != "M" && tl.value != "F" && tl.value != "?")
  {
    errors.report(tl.lineNo, "Bad gender", tl.text);
    return false;
  }
  player.gender = tl.value[0];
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
