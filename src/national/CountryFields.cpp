/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "CountryFields.h"
#include "../util/utils.h"


bool CountryFields::read(
  const string& fname,
  FileErrors& errors)
{
  sections.clear();

  string buffer;
  if (! readFile(fname, buffer))
  {
    errors.report("Cannot read " + fname);
    return false;
  }

  vector<string_view> lines;
  splitLines(buffer, lines);

  const unsigned before = errors.count();
  vector<FieldSpec> * current = nullptr;

  for (size_t i = 0; i < lines.size(); i++)
  {
    const size_t lineNo = i + 1;
    const string_view line = lines[i];
    if (line.empty())
    {
      current = nullptr;
      continue;
    }

    if (! current)
    {
      // A section starts with the file name and a colon.
      if (line.size() < 6 || line.back() != ':' ||
          line.substr(line.size() - 5) != ".txt:")
      {
        errors.report(lineNo, "Expected a file name like players.txt:",
          line);
        continue;
      }

      const string file(line.substr(0, line.size() - 1));
      auto [it, isNew] = sections.emplace(file, vector<FieldSpec>());
      if (! isNew)
        errors.report(lineNo, "File listed twice", line);
      current = &it->second;
      continue;
    }

    vector<string_view> words;
    splitWords(line, words);

    FieldSpec spec;
    spec.name = string(words[0]);
    spec.lineNo = lineNo;
    for (size_t w = 1; w < words.size(); w++)
    {
      const string_view word = words[w];
      if (word == "ignore" && ! spec.ignore)
        spec.ignore = true;
      else if (word.size() > 4 && word.substr(word.size() - 4) == ".txt" &&
          spec.file.empty())
        spec.file = string(word);
      else if (spec.year == 0 && parseYear(word, spec.year))
        ;
      else
        errors.report(lineNo, "Expected a file, a year or ignore after the field",
          line);
    }
    current->push_back(move(spec));
  }

  return errors.count() == before;
}


const vector<FieldSpec> * CountryFields::fields(const string& file) const
{
  const auto it = sections.find(file);
  return it == sections.end() ? nullptr : &it->second;
}
