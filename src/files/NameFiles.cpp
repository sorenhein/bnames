/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/


#include <iostream>
#include <fstream>
#include <filesystem>

#include "NameFiles.h"

#include "../control/Options.h"
#include "../util/utils.h"

namespace fs = std::filesystem;


NameFiles::NameFiles()
{
  NameFiles::reset();
}


void NameFiles::reset()
{
  nextNo = 0;
  files.clear();
}


void NameFiles::rewind()
{
  nextNo = 0;
}

size_t NameFiles::size()
{
  return files.size();
}


static FileTask makeEntry(
  const fs::path& names,
  const fs::path& orig)
{
  FileTask entry;
  entry.fileNames = names;
  entry.fileOrig = orig;
  entry.basedir = names.parent_path();
  entry.stemNames = names.stem();
  return entry;
}


static vector<string> splitComma(const string& s)
{
  vector<string> parts;
  size_t start = 0;

  while (true)
  {
    const size_t pos = s.find(',', start);
    const string piece = trimmed(s.substr(start,
      pos == string::npos ? string::npos : pos - start));

    if (! piece.empty())
      parts.push_back(piece);

    if (pos == string::npos)
      break;
    start = pos + 1;
  }
  return parts;
}


static bool matchesAll(
  const string& text, 
  const vector<string>& greps)
{
  for (const auto& g : greps)
  {
    if (text.find(g) == string::npos)
      return false;
  }
  return true;
}


bool NameFiles::add(const fs::path& names)
{
  error_code ec;

  if (! fs::is_regular_file(names, ec))
    return false;

  const fs::path orig = names.parent_path() / "orig.txt";
  if (! fs::is_regular_file(orig, ec))
  {
    cerr << "No orig.txt next to " << toUtf8(names) << "\n";
    return false;
  }

  files.push_back(makeEntry(names, orig));
  return true;
}


void NameFiles::set(const Options& options)
{
  if (options.fileInput.setFlag)
  {
    const fs::path names(options.fileInput.name);

    if (names.filename() != "names.txt")
      cerr << "Input file must be called names.txt: "
           << toUtf8(names) << "\n";
    else if (! add(names))
      cerr << "Cannot use " << toUtf8(names) << "\n";
    return;
  }

  error_code ec;
  const fs::path dir(options.dirInput.name);
  if (! fs::is_directory(dir, ec))
    return;

  vector<string> greps;
  if (options.tournamentGrep.setFlag)
    greps = splitComma(options.tournamentGrep.name);

  for (const auto& elem : fs::recursive_directory_iterator(dir))
  {
    if (! elem.is_directory())
      continue;

    if (! greps.empty())
    {
      const string rel = toUtf8(elem.path().lexically_relative(dir));
      if (! matchesAll(rel, greps))
        continue;
    }

    add(elem.path() / "names.txt");
  }
}


bool NameFiles::next(FileTask& file) 
{
  if (nextNo >= files.size())
    return false;

  file = files[nextNo++];
  return true;
}
