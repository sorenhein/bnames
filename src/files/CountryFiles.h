/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <vector>
#include <filesystem>

using namespace std;

struct Options;

struct CountryTask
{
  filesystem::path fileNames;
  filesystem::path filePlayers;
  filesystem::path fileSuppl;
  filesystem::path fileClubs;
};


class CountryFiles
{
  private:

    vector<CountryTask> files;

    unsigned nextNo;


  public:

    CountryFiles();

    void reset();

    void rewind();

    size_t size();

    void set(const Options& options);

    bool next(CountryTask& file);

    void print() const;
};
