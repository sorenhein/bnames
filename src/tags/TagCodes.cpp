/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <fstream>
#include <iostream>

#include "TagCodes.h"
#include "../util/utils.h"

using namespace std;


bool TagCodes::load(
  const filesystem::path& file,
  const string& sep,
  const vector<string>& names,
  const vector<string>& listFields,
  const vector<string>& plainFields,
  const size_t optional)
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

  if (optional >= names.size())
  {
    cerr << "TagCodes: too many optional fields.\n";
    return false;
  }

  fieldNames = names;
  numOptional = optional;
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

  vector<bool> isPlain(numFields, false);
  for (const auto& pf: plainFields)
  {
    const size_t f = TagCodes::fieldIndex(pf);
    if (f == numFields || isList[f])
    {
      cerr << "Unknown or list field as plain field " << pf << "\n";
      return false;
    }
    isPlain[f] = true;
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
    if (! line.empty() && line.front() != '#')
      TagCodes::addLine(line, sep, isList, isPlain,
        fname + " line " + to_string(lineNo));
  }
  return true;
}


void TagCodes::addLine(
  const string& line,
  const string& sep,
  const vector<bool>& isList,
  const vector<bool>& isPlain,
  const string& where)
{
  const size_t numFields = fieldNames.size();

  // The last field takes the rest of the line, so it may itself
  // contain the separator.
  vector<string> parts;
  splitTrimmed(line, sep, parts, numFields + 1);

  if (parts.size() + numOptional < numFields + 1)
  {
    cerr << where << ": expected " << numFields + 1 - numOptional;
    if (numOptional > 0)
      cerr << " to " << numFields + 1;
    cerr << " fields, got " << parts.size() << "\n";
    return;
  }
  parts.resize(numFields + 1);

  const string code = upperAscii(parts[0]);
  if (code.empty())
  {
    cerr << where << ": empty code\n";
    return;
  }

  vector<string> values(parts.begin() + 1, parts.end());

  for (size_t f = 0; f < numFields; f++)
    if (! values[f].empty() && ! isPlain[f])
      TagCodes::addValue(f, values[f], isList[f], code, where);

  if (! codeToFields.emplace(code, move(values)).second)
    cerr << where << ": duplicate code " << code << "\n";
}


void TagCodes::addValue(
  const size_t f,
  const string& value,
  const bool isList,
  const string& code,
  const string& where)
{
  vector<string> alternatives;
  if (isList)
    splitTrimmed(value, "|", alternatives);
  else
    alternatives.push_back(value);

  for (const auto& alt: alternatives)
  {
    if (alt.empty())
      cerr << where << ": empty " << fieldNames[f] << " alternative\n";
    else if (! fieldToCode[f].emplace(lowerAscii(alt), code).second)
      cerr << where << ": duplicate " << fieldNames[f] <<
        " '" << alt << "'\n";
  }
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


vector<string> TagCodes::codes() const
{
  vector<string> v;
  v.reserve(codeToFields.size());
  for (const auto& [code, values]: codeToFields)
    v.push_back(code);
  sort(v.begin(), v.end());
  return v;
}


size_t TagCodes::size() const
{
  return codeToFields.size();
}
