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


static FileTask makeEntry(const filesystem::path& p)
{
  FileTask entry;
  entry.fullname = p;
  entry.basedir = p.parent_path();
  entry.stem = p.stem();
  return entry;
}


void NameFiles::set(
  const Options& options,
  const string& basename)
{
  // dirname is the basis for a recursive search.
  // basename is the name of the file we're looking for (often with
  // multiple occurrences), such as names.txt

  if (options.fileInput.setFlag)
  {
    files.push_back(makeEntry(options.fileInput.name));
    return;
  }

  const filesystem::path dir(options.dirInput.name);

  if (! filesystem::exists(dir) || ! filesystem::is_directory(dir))
    return;
  
  for (const auto& elem: filesystem::recursive_directory_iterator(dir))
  {
    if (! elem.is_regular_file())
      continue;

    const auto& p = elem.path();
    if (p.filename().string() == basename)
      files.push_back(makeEntry(p));
  }
}


bool NameFiles::next(FileTask& file) 
{
  if (nextNo >= files.size())
    return false;

  file = files[nextNo++];
  return true;
}
