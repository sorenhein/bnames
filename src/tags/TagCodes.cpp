/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <fstream>
#include <iostream>

#include "TagCodes.h"
#include "../util/utils.h"

using namespace std;


bool TagCodes::load(
  const filesystem::path& file,
  const string& sep)
{
  if (sep.empty())
  {
    cerr << "Separator must not be empty.\n";
    return false;
  }

  ifstream in(file);
  if (! in)
  {
    cerr << "Cannot open " << toUtf8(file) << "\n";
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

    const auto pos = line.find(sep);
    if (pos == string::npos)
    {
      cerr << "countries line " << lineNo << ": no separator\n";
      continue;
    }

    const string code = upperAscii(trimmed(line.substr(0, pos)));
    const string name = lowerAscii(trimmed(line.substr(pos + sep.size())));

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


string TagCodes::codeToName(const string& code) const
{
  const auto it = codeToNameMap.find(upperAscii(code));
  return (it == codeToNameMap.end() ? "" : it->second);
}


string TagCodes::nameToCode(const string& name) const
{
  const auto it = nameToCodeMap.find(lowerAscii(name));
  return (it == nameToCodeMap.end() ? "" : it->second);
}


bool TagCodes::hasCode(const string& code) const
{
  return codeToNameMap.count(upperAscii(code)) > 0;
}


bool TagCodes::hasName(const string& name) const
{
  return nameToCodeMap.count(lowerAscii(name)) > 0;
}


size_t TagCodes::size() const
{
  return codeToNameMap.size();
}

