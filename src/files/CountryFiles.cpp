/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/


#include <iostream>
#include <fstream>
#include <filesystem>

#include "CountryFiles.h"

#include "../control/Options.h"
#include "../util/utils.h"

namespace fs = std::filesystem;


CountryFiles::CountryFiles()
{
  CountryFiles::reset();
}


void CountryFiles::reset()
{
  nextNo = 0;
  files.clear();
}


void CountryFiles::rewind()
{
  nextNo = 0;
}

size_t CountryFiles::size()
{
  return files.size();
}


void CountryFiles::set(const Options& options)
{
  if (! options.dirCountry.setFlag)
    return;

  const fs::path dir(options.dirCountry.name);

  if (! fs::exists(dir) || ! fs::is_directory(dir))
    return;
  
  for (const auto& elem: fs::directory_iterator(dir))
  {
    if (! elem.is_directory())
      continue;

    const auto& sub = elem.path();
    const auto country = sub.filename();
    const auto players = sub / "players.txt";
    const auto fields = sub / "fields.txt";

    error_code ec;
    const bool haveP = fs::is_regular_file(players, ec);
    const bool haveF = fs::is_regular_file(fields, ec);

    if (! haveP || ! haveF)
    {
      cerr << "Missing in " << toUtf8(sub) << ":" <<
       (haveP ? "" : " players.txt") <<
       (haveF ? "" : "fields.txt") << "\n";
      continue;
    }

    auto suppl = sub / "supplement.txt";
    if (! fs::is_regular_file(suppl, ec))
      suppl.clear();

    auto clubs = sub / "clubs.txt";
    if (! fs::is_regular_file(clubs, ec))
      clubs.clear();

    auto cfields = sub / "cfields.txt";
    if (! fs::is_regular_file(cfields, ec))
      cfields.clear();

    files.push_back({country, players, fields, suppl, clubs, cfields});
  }
}


bool CountryFiles::next(CountryTask& file) 
{
  if (nextNo >= files.size())
    return false;

  file = files[nextNo++];
  return true;
}
