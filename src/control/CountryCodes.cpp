/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <fstream>
#include <iostream>

#include "CountryCodes.h"
#include "../util/utils.h"

using namespace std;

CountryCodes countryCodes;


bool CountryCodes::load(const filesystem::path& file)
{
  ifstream in(file);
  if (! in)
  {
    cerr << "Cannot open " << file.u8string().size() << "\n";
    return false;
  }

  codeToNameMap.clear();
  nameToCodeMap.clear();

  string line;
  unsigned lineNo = 0;

  while (getline(in, line))
  {
    lineNo++;
    line = trimmed(line);
    if (line.empty() || line.front() == '#')
      continue;

    const auto comma = line.find(',');
    if (comma == string::npos)
    {
      cerr << "countries line " << lineNo << ": no comma\n";
      continue;
    }

    const string code = upperAscii(trimmed(line.substr(0, comma)));
    const string name = lowerAscii(trimmed(line.substr(comma + 1)));

    if (code.empty() || name.empty())
    {
      cerr << "countries line " << lineNo << ": empty field\n";
      continue;
    }

    if (! codeToNameMap.emplace(code, name).second)
      cerr << "countries line " << lineNo << ": duplicate code "
           << code << "\n";

    if (! nameToCodeMap.emplace(name, code).second)
      cerr << "countries line " << lineNo << ": duplicate name "
           << name << "\n";
  }
  return true;
}


string CountryCodes::codeToName(const string& code) const
{
  const auto it = codeToNameMap.find(upperAscii(code));
  return (it == codeToNameMap.end() ? "" : it->second);
}


string CountryCodes::nameToCode(const string& name) const
{
  const auto it = nameToCodeMap.find(lowerAscii(name));
  return (it == nameToCodeMap.end() ? "" : it->second);
}


bool CountryCodes::hasCode(const string& code) const
{
  return codeToNameMap.count(upperAscii(code)) > 0;
}


bool CountryCodes::hasName(const string& name) const
{
  return nameToCodeMap.count(lowerAscii(name)) > 0;
}


size_t CountryCodes::size() const
{
  return codeToNameMap.size();
}

