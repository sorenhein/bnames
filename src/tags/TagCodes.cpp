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
  const string& sep,
  const vector<string>& names,
  const vector<string>& listFields)
{
  if (sep.empty())
  {
    cerr << "Separator must not be empty.\n";
    return false;
  }

  if (names.empty())
  {
    cerr << "TagCodes needs at least one field name.\n";
    return false;
  }

  ifstream in(file);
  if (! in)
  {
    cerr << "Cannot open " << toUtf8(file) << "\n";
    return false;
  }

  fieldNames = names;
  const size_t numFields = fieldNames.size();

  vector<bool> isList(numFields, false);
  for (const auto& lf: listFields)
  {
    const size_t f = TagCodes::fieldIndex(lf);
    if (f == numFields)
    {
      cerr << "Unknown list field " << lf << "\n";
      return false;
    }
    isList[f] = true;
  }

  codeToFields.clear();
  fieldToCode.assign(numFields, {});

  const string fname = toUtf8(file.filename());

  string line;
  unsigned lineNo = 0;

  while (getline(in, line))
  {
    lineNo++;
    line = trimmed(line);
    if (line.empty() || line.front() == '#')
      continue;

    // The code, then the fields.  The last field takes the rest of
    // the line, so it may itself contain the separator.
    vector<string> parts;
    size_t start = 0;
    while (parts.size() < numFields)
    {
      const auto pos = line.find(sep, start);
      if (pos == string::npos)
        break;
      parts.push_back(trimmed(line.substr(start, pos - start)));
      start = pos + sep.size();
    }
    parts.push_back(trimmed(line.substr(start)));

    if (parts.size() != numFields + 1)
    {
      cerr << fname << " line " << lineNo << ": expected " <<
        numFields + 1 << " fields, got " << parts.size() << "\n";
      continue;
    }

    const string code = upperAscii(parts[0]);
    if (code.empty())
    {
      cerr << fname << " line " << lineNo << ": empty code\n";
      continue;
    }

    vector<string> values(parts.begin() + 1, parts.end());

    for (size_t f = 0; f < numFields; f++)
    {
      if (values[f].empty())
        continue;

      vector<string> alternatives;
      if (isList[f])
      {
        size_t from = 0;
        while (true)
        {
          const size_t bar = values[f].find('|', from);
          alternatives.push_back(
            trimmed(values[f].substr(from, bar - from)));
          if (bar == string::npos)
            break;
          from = bar + 1;
        }
      }
      else
        alternatives.push_back(values[f]);

      for (const auto& alt: alternatives)
      {
        if (alt.empty())
          cerr << fname << " line " << lineNo << ": empty " <<
            fieldNames[f] << " alternative\n";
        else if (! fieldToCode[f].emplace(lowerAscii(alt), code).second)
          cerr << fname << " line " << lineNo << ": duplicate " <<
            fieldNames[f] << " '" << alt << "'\n";
      }
    }

    if (! codeToFields.emplace(code, move(values)).second)
      cerr << fname << " line " << lineNo << ": duplicate code " <<
        code << "\n";
  }
  return true;
}


size_t TagCodes::fieldIndex(const string& fieldName) const
{
  for (size_t f = 0; f < fieldNames.size(); f++)
    if (fieldNames[f] == fieldName)
      return f;
  return fieldNames.size();
}


string TagCodes::lookup(
  const string& code,
  const size_t field) const
{
  if (field >= fieldNames.size())
    return "";

  const auto it = codeToFields.find(upperAscii(code));
  return (it == codeToFields.end() ? "" : it->second[field]);
}


string TagCodes::lookup(
  const string& code,
  const string& fieldName) const
{
  return TagCodes::lookup(code, TagCodes::fieldIndex(fieldName));
}


string TagCodes::code(
  const size_t field,
  const string& value) const
{
  if (field >= fieldNames.size())
    return "";

  const auto& m = fieldToCode[field];
  const auto it = m.find(lowerAscii(value));
  return (it == m.end() ? "" : it->second);
}


string TagCodes::code(
  const string& fieldName,
  const string& value) const
{
  return TagCodes::code(TagCodes::fieldIndex(fieldName), value);
}


string TagCodes::codeInFields(
  const vector<string>& names,
  const string& value) const
{
  for (const auto& name: names)
  {
    const string c = TagCodes::code(name, value);
    if (! c.empty())
      return c;
  }
  return "";
}


bool TagCodes::hasCode(const string& code) const
{
  return codeToFields.count(upperAscii(code)) > 0;
}


size_t TagCodes::size() const
{
  return codeToFields.size();
}
