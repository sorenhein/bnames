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
  filesystem::path dirCountry; // For example denmark
  filesystem::path filePlayers;
  filesystem::path fileFields;
  filesystem::path fileSuppl;
  filesystem::path fileClubs;
  filesystem::path fileClubFields;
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
