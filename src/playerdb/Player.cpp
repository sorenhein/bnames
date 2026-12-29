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
  {"NAME_DISPLAY", &Player::parseNameDisplay},
  {"COUNTRY", &Player::parseCountry},
  {"COUNTRY_DEPRECATED", &Player::parseCountryOld},
  {"WBF", &Player::parseWBF},
  {"WBF_DEPRECATED", &Player::parseWBFOld},
  {"WBF_DELETED", &Player::parseWBFOld},
  {"NBO", &Player::parseNBO},
  {"NBO_DEPRECATED", &Player::parseNBOOld},
  {"NBO_RANK", &Player::parseNBORank},
  {"NBO_INDEX", &Player::parseNBOIndex},
  {"GENDER", &Player::parseGender},
  {"BIRTH_EXACT", &Player::parseBirth},
  {"DEATH_EXACT", &Player::parseDeath},
  {"DECEASED", &Player::parseDeceased},
  {"TOURNAMENT", &Player::parseTournament},
  {"WBF_ACTIVE", &Player::parseActive},
  {"WBF_PARTNERS", &Player::parsePartners},
  {"WBF_CAPS_OPEN", &Player::parseCaps},
  {"WBF_CAPS_JUNIORS", &Player::parseCaps},
  {"WBF_CAPS_SENIORS", &Player::parseCaps},
  {"WBF_CAPS_WOMEN", &Player::parseCaps},
  {"WBF_CAPS_MIXED", &Player::parseCaps},
  {"WBF_TEAMS", &Player::parseTeams},
  {"WBF_OPEN", &Player::parseRanking},
  {"WBF_MIXED", &Player::parseRanking},
  {"WBF_SENIOR", &Player::parseRanking},
  {"WBF_WOMEN", &Player::parseRanking}
};


const TagRules& Player::rules()
{
  static const TagRules rules = []()
  {
    TagRules r;
    r.what = "player";
    for (const auto& [tag, parser]: Player::tagParsers)
      r.known.insert(tag);
    r.repeatable = {"COUNTRY_DEPRECATED", "WBF_DEPRECATED", "WBF_DELETED",
      "NBO", "NBO_RANK", "NBO_INDEX", "TOURNAMENT", "WBF_PARTNERS",
      "WBF_CAPS_OPEN", "WBF_CAPS_JUNIORS", "WBF_CAPS_SENIORS",
      "WBF_CAPS_WOMEN", "WBF_CAPS_MIXED", "WBF_TEAMS"};
    r.mandatory = {"NAME", "COUNTRY", "WBF", "GENDER"};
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


bool Player::setNBO(
  const TagLine& tl,
  const Context& ctx,
  NBONumber& nbo) const
{
  string error;
  if (! nbo.set(tl.value, ctx.countries, error))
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


// Kept as written, not used yet.
bool Player::parseNameDisplay(
  const TagLine& tl,
  [[maybe_unused]] const Context& ctx)
{
  playerNameDisplay = string(tl.value);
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


bool Player::parseWBF(
  const TagLine& tl,
  const Context& ctx)
{
  if (! parseUnsigned(tl.value, playerWBF))
  {
    ctx.errors.report(tl.lineNo, "Bad WBF number", tl.text);
    return false;
  }
  return true;
}


bool Player::parseWBFOld(
  const TagLine& tl,
  const Context& ctx)
{
  unsigned wbf;
  if (! parseUnsigned(tl.value, wbf))
  {
    ctx.errors.report(tl.lineNo, "Bad WBF number", tl.text);
    return false;
  }
  if (std::find(playerWBFOld.begin(), playerWBFOld.end(), wbf) !=
      playerWBFOld.end())
  {
    ctx.errors.report(tl.lineNo, "Repeated old WBF number", tl.text);
    return false;
  }
  playerWBFOld.push_back(wbf);
  if (tl.tag == "WBF_DELETED")
    playerWBFDeleted.push_back(wbf);
  return true;
}


bool Player::parseNBO(
  const TagLine& tl,
  const Context& ctx)
{
  if (playerNBO.empty() && playerNBO.prefixCountry().empty())
    return Player::setNBO(tl, ctx, playerNBO);

  NBONumber more;
  if (! Player::setNBO(tl, ctx, more))
    return false;
  playerNBOMore.push_back(move(more));
  return true;
}


bool Player::parseNBOOld(
  const TagLine& tl,
  const Context& ctx)
{
  return Player::setNBO(tl, ctx, playerNBOOld);
}


bool Player::setPosition(
  const TagLine& tl,
  const Context& ctx,
  vector<NBONumber>& list) const
{
  NBONumber pos;
  if (! Player::setNBO(tl, ctx, pos))
    return false;

  unsigned r;
  if (! parseUnsigned(pos.memberNo(), r) || r == 0)
  {
    ctx.errors.report(tl.lineNo, "Expected a number after the NBO code",
      tl.text);
    return false;
  }

  for (const auto& other: list)
    if (other.nbo() == pos.nbo())
    {
      ctx.errors.report(tl.lineNo, "Repeated " + string(tl.tag) +
        " of " + pos.nbo(), tl.text);
      return false;
    }
  list.push_back(move(pos));
  return true;
}


bool Player::parseNBORank(
  const TagLine& tl,
  const Context& ctx)
{
  return Player::setPosition(tl, ctx, playerNBORanks);
}


bool Player::parseNBOIndex(
  const TagLine& tl,
  const Context& ctx)
{
  return Player::setPosition(tl, ctx, playerNBOIndices);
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


bool Player::parseDeceased(
  const TagLine& tl,
  const Context& ctx)
{
  // Format: a year, as of which the player is known to be dead (the
  // year of death is not known).
  return Player::addYear(tl, ctx, tl.value, "Bad deceased year",
    &PlayerYears::setDeadBy);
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


bool Player::parseActive(
  const TagLine& tl,
  const Context& ctx)
{
  // Format: ranges separated by ", ", each "first-last (count)" or
  // "year (count)", in increasing order without overlaps.
  string_view rest = tl.value;
  while (true)
  {
    const size_t comma = rest.find(", ");
    const string_view range = rest.substr(0, comma);

    const size_t open = range.find(" (");
    bool ok = (open != string_view::npos && range.size() > open + 3 &&
      range.back() == ')');
    ActiveRange ar{0, 0, 0};
    if (ok)
    {
      const string_view years = range.substr(0, open);
      const size_t dash = years.find('-');
      ok = parseYear(years.substr(0, dash), ar.first);
      if (dash == string_view::npos)
        ar.last = ar.first;
      else
        ok = ok && parseYear(years.substr(dash + 1), ar.last);
      ok = ok && parseUnsigned(range.substr(open + 2,
        range.size() - open - 3), ar.count);
      ok = ok && ar.first <= ar.last && ar.count > 0 &&
        (dash == string_view::npos || ar.first < ar.last);
      ok = ok && (playerActive.empty() ||
        playerActive.back().last < ar.first);
    }
    if (! ok)
    {
      ctx.errors.report(tl.lineNo, "Bad active range '" +
        string(range) + "'", tl.text);
      playerActive.clear();
      return false;
    }
    playerActive.push_back(ar);

    if (comma == string_view::npos)
      return true;
    rest = rest.substr(comma + 2);
  }
}


bool Player::parsePartners(
  const TagLine& tl,
  const Context& ctx)
{
  // Format: entries separated by ", ", each "wbf (count)".
  string_view rest = tl.value;
  while (true)
  {
    const size_t comma = rest.find(", ");
    const string_view entry = rest.substr(0, comma);

    const size_t open = entry.find(" (");
    unsigned wbf = 0, count = 0;
    const bool ok = open != string_view::npos &&
      entry.size() > open + 3 && entry.back() == ')' &&
      parseUnsigned(entry.substr(0, open), wbf) && wbf > 0 &&
      parseUnsigned(entry.substr(open + 2, entry.size() - open - 3),
        count) && count > 0;
    if (! ok)
    {
      ctx.errors.report(tl.lineNo, "Bad partner '" + string(entry) + "'",
        tl.text);
      return false;
    }
    playerPartners.emplace_back(wbf, count);

    if (comma == string_view::npos)
      return true;
    rest = rest.substr(comma + 2);
  }
}


bool Player::parseCounted(
  const TagLine& tl,
  const Context& ctx,
  const string& what,
  vector<pair<string, unsigned>>& entries)
{
  // Format: entries separated by ", ", each "name (count)", where the
  // name has no parentheses.
  string_view rest = tl.value;
  while (true)
  {
    const size_t comma = rest.find(", ");
    const string_view entry = rest.substr(0, comma);

    const size_t open = entry.find(" (");
    unsigned count = 0;
    const bool ok = open != string_view::npos && open > 0 &&
      entry.size() > open + 3 && entry.back() == ')' &&
      entry.substr(0, open).find_first_of("()") == string_view::npos &&
      parseUnsigned(entry.substr(open + 2, entry.size() - open - 3),
        count) && count > 0;
    if (! ok)
    {
      ctx.errors.report(tl.lineNo, "Bad " + what + " '" + string(entry) +
        "'", tl.text);
      return false;
    }
    entries.emplace_back(string(entry.substr(0, open)), count);

    if (comma == string_view::npos)
      return true;
    rest = rest.substr(comma + 2);
  }
}


bool Player::parseCaps(
  const TagLine& tl,
  const Context& ctx)
{
  // WBF_CAPS_<category>; the categories are in tagParsers.
  static const unordered_map<string_view, CapCategory> categories =
  {
    {"WBF_CAPS_OPEN", CAPS_OPEN},
    {"WBF_CAPS_JUNIORS", CAPS_JUNIORS},
    {"WBF_CAPS_SENIORS", CAPS_SENIORS},
    {"WBF_CAPS_WOMEN", CAPS_WOMEN},
    {"WBF_CAPS_MIXED", CAPS_MIXED}
  };
  return Player::parseCounted(tl, ctx, "cap",
    playerCaps[categories.at(tl.tag)]);
}


bool Player::parseTeams(
  const TagLine& tl,
  const Context& ctx)
{
  return Player::parseCounted(tl, ctx, "team", playerTeams);
}


bool Player::parseRanking(
  const TagLine& tl,
  const Context& ctx)
{
  for (size_t i = 0; i < NUM_RANKING_LISTS; i++)
  {
    const RankingList list = static_cast<RankingList>(i);
    if (tl.tag != rankingTag(list))
      continue;

    string error;
    if (! playerRankings[i].set(tl.value, list, error))
    {
      ctx.errors.report(tl.lineNo, error, tl.text);
      return false;
    }
    return true;
  }
  return false;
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
    unsigned wbf;
    if ((tl.tag == "WBF_DEPRECATED" || tl.tag == "WBF_DELETED") &&
        parseUnsigned(tl.value, wbf) &&
        wbf == playerWBF)
    {
      errors.report(tl.lineNo, string(tl.tag) + " is the WBF number",
        tl.text);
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


unsigned Player::wbf() const
{
  return playerWBF;
}


const PlayerName& Player::name() const
{
  return playerName;
}


const string& Player::nameDisplay() const
{
  return playerNameDisplay;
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


const NBONumber& Player::nbo() const
{
  return playerNBO;
}


vector<NBONumber> Player::nboAll() const
{
  vector<NBONumber> all;
  if (! playerNBO.empty() || ! playerNBO.prefixCountry().empty())
    all.push_back(playerNBO);
  all.insert(all.end(), playerNBOMore.begin(), playerNBOMore.end());
  return all;
}


const NBONumber& Player::nboOld() const
{
  return playerNBOOld;
}


namespace
{
  const NBONumber& ofCountry(
    const vector<NBONumber>& list,
    const string& country)
  {
    static const NBONumber none;
    for (const auto& n: list)
      if (n.nbo() == country)
        return n;
    return none;
  }
}


const vector<NBONumber>& Player::nboRanks() const
{
  return playerNBORanks;
}


const NBONumber& Player::nboRank(const string& country) const
{
  return ofCountry(playerNBORanks, country);
}


const vector<NBONumber>& Player::nboIndices() const
{
  return playerNBOIndices;
}


const NBONumber& Player::nboIndex(const string& country) const
{
  return ofCountry(playerNBOIndices, country);
}


const PlayerYears& Player::years() const
{
  return playerYears;
}


const WBFRanking& Player::ranking(const RankingList list) const
{
  return playerRankings[static_cast<size_t>(list)];
}


const vector<unsigned>& Player::wbfOld() const
{
  return playerWBFOld;
}


bool Player::wbfDeleted(const unsigned wbf) const
{
  return std::find(playerWBFDeleted.begin(), playerWBFDeleted.end(), wbf) !=
    playerWBFDeleted.end();
}
