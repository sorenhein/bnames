/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/


#include <iostream>
#include <fstream>

#include "PlayerDB.h"

#include "../control/Options.h"
#include "../tags/TagCodes.h"
#include "../util/utils.h"


// Years of birth, death and tournaments must be in this range.

static const unsigned YEAR_MIN = 1900;
static const unsigned YEAR_MAX = 2030;


// A line of the EBL file, for error messages.

struct LineRef
{
  size_t no;
  string_view text;
};


// Which tags a player block has had so far.

struct PlayerSeen
{
  bool name = false;
  bool namePreferred = false;
  bool country = false;
  bool ebl = false;
  bool wbf = false;
  bool wbfDeprecated = false;
  bool gender = false;
  bool birth = false;
  bool death = false;
};


static void reportError(
  const LineRef& ref,
  const string& msg)
{
  cerr << "EBL file, line " << ref.no << ": " << msg;
  if (! ref.text.empty())
    cerr << ": '" << ref.text << "'";
  cerr << "\n";
}


// For tags that may only appear once in a player block.

static bool checkOnce(
  bool& seen,
  const LineRef& ref)
{
  if (seen)
  {
    reportError(ref, "Repeated field");
    return false;
  }
  seen = true;
  return true;
}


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
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.name, ref))
    return false;
  player.name = value;
  return true;
}


bool PlayerDB::parseNamePreferred(
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.namePreferred, ref))
    return false;
  player.namePreferred = value;
  return true;
}


bool PlayerDB::parseNameDeprecated(
  const string_view value,
  [[maybe_unused]] const LineRef& ref,
  Player& player,
  [[maybe_unused]] PlayerSeen& seen) const
{
  // May repeat.
  player.namesDeprecated.emplace_back(value);
  return true;
}


bool PlayerDB::countryCode(
  const string_view value,
  const LineRef& ref,
  string& code) const
{
  // Countries are written by display name and stored as their code.
  code = countries->code("display", string(value));
  if (code.empty())
  {
    reportError(ref, "Unknown country");
    return false;
  }
  return true;
}


bool PlayerDB::parseCountry(
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.country, ref))
    return false;
  return PlayerDB::countryCode(value, ref, player.country);
}


bool PlayerDB::parseCountryDeprecated(
  const string_view value,
  const LineRef& ref,
  Player& player,
  [[maybe_unused]] PlayerSeen& seen) const
{
  // May repeat.
  string code;
  if (! PlayerDB::countryCode(value, ref, code))
    return false;
  player.countriesDeprecated.push_back(move(code));
  return true;
}


bool PlayerDB::parseEBL(
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.ebl, ref))
    return false;
  if (! parseUnsigned(value, player.ebl))
  {
    reportError(ref, "Bad EBL number");
    return false;
  }
  return true;
}


bool PlayerDB::splitWBF(
  const string_view value,
  const LineRef& ref,
  string& nbo,
  string& memberNo) const
{
  // Placeholder numbers such as EGY&500004 are dropped.
  if (value.find('&') != string_view::npos)
    return true;

  // A three-letter WBF code, then the member number: upper-case
  // letters, digits and '-', with at least one digit.
  // Examples: NED6630332, USAK076578, ITABRN123, CHI24882917-6.
  if (value.size() < 4)
  {
    reportError(ref, "WBF number too short");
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
      reportError(ref, "Bad WBF member number");
      return false;
    }
  }

  if (! hasDigit)
  {
    reportError(ref, "WBF member number has no digits");
    return false;
  }

  // The WBF code is stored as our own country code.
  nbo = countries->code("wbf", string(prefix));
  if (nbo.empty())
  {
    reportError(ref, "Unknown WBF country code");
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
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.wbf, ref))
    return false;
  return PlayerDB::splitWBF(value, ref, player.nbo, player.nboMemberNo);
}


bool PlayerDB::parseWBFDeprecated(
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.wbfDeprecated, ref))
    return false;
  return PlayerDB::splitWBF(value, ref,
    player.nboDeprecated, player.nboMemberNoDeprecated);
}


bool PlayerDB::parseGender(
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.gender, ref))
    return false;
  if (value != "M" && value != "F" && value != "?")
  {
    reportError(ref, "Bad gender");
    return false;
  }
  player.gender = value[0];
  return true;
}


bool PlayerDB::parseBirth(
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.birth, ref))
    return false;
  if (! parseUnsignedInRange(value, YEAR_MIN, YEAR_MAX, player.birth))
  {
    reportError(ref, "Bad birth year");
    return false;
  }
  return true;
}


bool PlayerDB::parseDeath(
  const string_view value,
  const LineRef& ref,
  Player& player,
  PlayerSeen& seen) const
{
  if (! checkOnce(seen.death, ref))
    return false;
  if (! parseUnsignedInRange(value, YEAR_MIN, YEAR_MAX, player.death))
  {
    reportError(ref, "Bad death year");
    return false;
  }
  return true;
}


bool PlayerDB::parseTournament(
  const string_view value,
  const LineRef& ref,
  Player& player,
  [[maybe_unused]] PlayerSeen& seen) const
{
  // Format: id|year|partner.  Only the year is kept, as the
  // range of active years.
  const size_t p1 = value.find('|');
  const size_t p2 = (p1 == string_view::npos ?
    string_view::npos : value.find('|', p1 + 1));

  unsigned year;
  if (p2 == string_view::npos ||
      ! parseUnsignedInRange(value.substr(p1 + 1, p2 - p1 - 1),
          YEAR_MIN, YEAR_MAX, year))
  {
    reportError(ref, "Bad tournament");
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
  PlayerSeen seen;

  for (size_t i = 0; i < lines.size(); i++)
  {
    const LineRef ref{firstLineNo + i, lines[i]};

    string_view key, value;
    splitOnce(ref.text, ' ', key, value);

    const auto it = tagParsers.find(key);
    if (it == tagParsers.end())
    {
      reportError(ref, "Unknown field");
      return false;
    }

    if (! (this->*(it->second))(value, ref, player, seen))
      return false;
  }

  if (! seen.name || ! seen.country || ! seen.ebl || ! seen.gender)
  {
    reportError({firstLineNo, lines[0]},
      "Player lacks NAME, COUNTRY, EBL or GENDER");
    return false;
  }

  return true;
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
    reportError({firstLineNo, lines[0]}, "Bad EBL_PREFERRED block");
    return false;
  }

  auto it = players.find(eblNew);
  if (it == players.end())
  {
    reportError({firstLineNo + 1, lines[1]}, "Preferred player not present");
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
    reportError({firstLineNo, lines[0]}, "Duplicate EBL number");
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

  countries = &countryCodes;

  // Read the whole file in one go.
  ifstream fin(options.fileEBL.name, ios::binary | ios::ate);
  if (! fin)
  {
    cerr << "Cannot open EBL file " << options.fileEBL.name << "\n";
    return false;
  }

  string buffer(static_cast<size_t>(fin.tellg()), '\0');
  fin.seekg(0);
  fin.read(buffer.data(), static_cast<streamsize>(buffer.size()));
  fin.close();

  const string_view text(buffer);

  // Blocks are separated by empty lines.
  vector<string_view> lines;
  size_t firstLineNo = 0;
  size_t lineNo = 0;
  size_t pos = 0;
  unsigned numErrors = 0;

  auto flush = [&]()
  {
    if (lines.empty())
      return;
    if (! PlayerDB::processBlock(lines, firstLineNo))
      numErrors++;
    lines.clear();
  };

  while (pos < text.size())
  {
    size_t end = text.find('\n', pos);
    if (end == string_view::npos)
      end = text.size();

    string_view line = text.substr(pos, end - pos);
    if (! line.empty() && line.back() == '\r')
      line.remove_suffix(1);

    lineNo++;
    pos = end + 1;

    if (line.empty())
      flush();
    else
    {
      if (lines.empty())
        firstLineNo = lineNo;
      lines.push_back(line);
    }
  }
  flush();

  countries = nullptr;
  return numErrors == 0;
}
