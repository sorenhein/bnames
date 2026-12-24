/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>

#include "Player.h"

#include "../tags/TagCodes.h"
#include "../util/FileErrors.h"
#include "../util/TagLines.h"
#include "../util/utils.h"


const unordered_map<string_view, Player::TagParser> Player::tagParsers =
{
  {"NAME", &Player::parseName},
  {"COUNTRY", &Player::parseCountry},
  {"COUNTRY_DEPRECATED", &Player::parseCountryOld},
  {"EBL", &Player::parseEBL},
  {"EBL_DEPRECATED", &Player::parseEBLOld},
  {"WBF", &Player::parseWBF},
  {"WBF_DEPRECATED", &Player::parseWBFOld},
  {"GENDER", &Player::parseGender},
  {"BIRTH_EXACT", &Player::parseBirth},
  {"DEATH_EXACT", &Player::parseDeath},
  {"TOURNAMENT", &Player::parseTournament}
};


const TagRules& Player::rules()
{
  static const TagRules rules = []()
  {
    TagRules r;
    r.what = "player";
    for (const auto& [tag, parser]: Player::tagParsers)
      r.known.insert(tag);
    r.repeatable = {"COUNTRY_DEPRECATED", "EBL_DEPRECATED", "WBF",
      "TOURNAMENT"};
    r.mandatory = {"NAME", "COUNTRY", "EBL", "GENDER"};
    return r;
  }();
  return rules;
}


bool Player::countryCode(
  const TagLine& tl,
  const Context& ctx,
  string& code) const
{
  // Countries are written by display name (or alias) and stored as
  // their code.
  code = ctx.countries.codeInFields({"display", "aliases"},
    string(tl.value));
  if (code.empty())
  {
    ctx.errors.report(tl.lineNo, "Unknown country", tl.text);
    return false;
  }
  return true;
}


bool Player::setWBF(
  const TagLine& tl,
  const Context& ctx,
  WBFNumber& wbf) const
{
  string error;
  if (! wbf.set(tl.value, ctx.countries, error))
  {
    ctx.errors.report(tl.lineNo, error, tl.text);
    return false;
  }
  return true;
}


bool Player::parseName(
  const TagLine& tl,
  const Context& ctx)
{
  string error;
  if (! playerName.parse(tl.value, error))
  {
    ctx.errors.report(tl.lineNo, error, tl.text);
    return false;
  }
  return true;
}


bool Player::parseCountry(
  const TagLine& tl,
  const Context& ctx)
{
  return Player::countryCode(tl, ctx, playerCountry);
}


bool Player::parseCountryOld(
  const TagLine& tl,
  const Context& ctx)
{
  string code;
  if (! Player::countryCode(tl, ctx, code))
    return false;
  playerCountriesOld.push_back(move(code));
  return true;
}


bool Player::parseEBL(
  const TagLine& tl,
  const Context& ctx)
{
  if (! parseUnsigned(tl.value, playerEBL))
  {
    ctx.errors.report(tl.lineNo, "Bad EBL number", tl.text);
    return false;
  }
  return true;
}


bool Player::parseEBLOld(
  const TagLine& tl,
  const Context& ctx)
{
  unsigned ebl;
  if (! parseUnsigned(tl.value, ebl))
  {
    ctx.errors.report(tl.lineNo, "Bad EBL number", tl.text);
    return false;
  }
  if (std::find(playerEBLOld.begin(), playerEBLOld.end(), ebl) !=
      playerEBLOld.end())
  {
    ctx.errors.report(tl.lineNo, "Repeated EBL_DEPRECATED", tl.text);
    return false;
  }
  playerEBLOld.push_back(ebl);
  return true;
}


bool Player::parseWBF(
  const TagLine& tl,
  const Context& ctx)
{
  if (playerWBF.empty() && playerWBF.prefixCountry().empty())
    return Player::setWBF(tl, ctx, playerWBF);

  WBFNumber more;
  if (! Player::setWBF(tl, ctx, more))
    return false;
  playerWBFMore.push_back(move(more));
  return true;
}


bool Player::parseWBFOld(
  const TagLine& tl,
  const Context& ctx)
{
  return Player::setWBF(tl, ctx, playerWBFOld);
}


bool Player::parseGender(
  const TagLine& tl,
  const Context& ctx)
{
  if (! playerGender.set(tl.value))
  {
    ctx.errors.report(tl.lineNo, "Bad gender", tl.text);
    return false;
  }
  return true;
}


bool Player::addYear(
  const TagLine& tl,
  const Context& ctx,
  const string_view yearText,
  const string& badYear,
  YearSetter setter)
{
  unsigned year;
  if (! parseYear(yearText, year))
  {
    ctx.errors.report(tl.lineNo, badYear, tl.text);
    return false;
  }

  string error;
  if (! (playerYears.*setter)(year, error))
  {
    ctx.errors.report(tl.lineNo, error, tl.text);
    return false;
  }
  return true;
}


bool Player::parseBirth(
  const TagLine& tl,
  const Context& ctx)
{
  return Player::addYear(tl, ctx, tl.value, "Bad birth year",
    &PlayerYears::setBirth);
}


bool Player::parseDeath(
  const TagLine& tl,
  const Context& ctx)
{
  return Player::addYear(tl, ctx, tl.value, "Bad death year",
    &PlayerYears::setDeath);
}


bool Player::parseTournament(
  const TagLine& tl,
  const Context& ctx)
{
  // Format: id|year|partner.  Only the year is kept: the player was
  // alive and playing then.
  const size_t p1 = tl.value.find('|');
  const size_t p2 = (p1 == string_view::npos ?
    string_view::npos : tl.value.find('|', p1 + 1));
  const string_view yearText = (p2 == string_view::npos ? string_view() :
    tl.value.substr(p1 + 1, p2 - p1 - 1));

  return Player::addYear(tl, ctx, yearText, "Bad tournament",
    &PlayerYears::addActive);
}


bool Player::read(
  const vector<string_view>& lines,
  const size_t firstLineNo,
  const TagCodes& countries,
  FileErrors& errors)
{
  vector<TagLine> tagLines;
  bool ok = readTags(lines, 0, lines.size(), firstLineNo,
    Player::rules(), errors, tagLines);

  const Context ctx{countries, errors};
  const TagLine * nameLine = nullptr;
  for (const auto& tl: tagLines)
  {
    const auto it = tagParsers.find(tl.tag);
    if (! (this->*(it->second))(tl, ctx))
      ok = false;
    if (tl.tag == "NAME")
      nameLine = &tl;
  }

  // An old number is not the current one.
  for (const auto& tl: tagLines)
  {
    unsigned ebl;
    if (tl.tag == "EBL_DEPRECATED" && parseUnsigned(tl.value, ebl) &&
        ebl == playerEBL)
    {
      errors.report(tl.lineNo, "EBL_DEPRECATED is the EBL number", tl.text);
      ok = false;
    }
  }

  // Some titles are only used in certain countries.
  string titleWord;
  if (nameLine && ! playerCountry.empty() &&
      ! playerName.getTitle().validFor(playerCountry, titleWord))
  {
    errors.report(nameLine->lineNo, "Title " + titleWord +
      " not used in " + countries.lookup(playerCountry, "display"),
      nameLine->text);
    ok = false;
  }

  return ok;
}


unsigned Player::ebl() const
{
  return playerEBL;
}


const PlayerName& Player::name() const
{
  return playerName;
}


const string& Player::country() const
{
  return playerCountry;
}


const PlayerGender& Player::gender() const
{
  return playerGender;
}


const vector<string>& Player::countriesOld() const
{
  return playerCountriesOld;
}


const WBFNumber& Player::wbf() const
{
  return playerWBF;
}


vector<WBFNumber> Player::wbfAll() const
{
  vector<WBFNumber> all;
  if (! playerWBF.empty() || ! playerWBF.prefixCountry().empty())
    all.push_back(playerWBF);
  all.insert(all.end(), playerWBFMore.begin(), playerWBFMore.end());
  return all;
}


const WBFNumber& Player::wbfOld() const
{
  return playerWBFOld;
}


const PlayerYears& Player::years() const
{
  return playerYears;
}


const vector<unsigned>& Player::eblOld() const
{
  return playerEBLOld;
}
