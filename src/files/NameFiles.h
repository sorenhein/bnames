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

struct FileTask
{
  filesystem::path fullname;
  filesystem::path basedir;
  filesystem::path stem;
};


class NameFiles
{
  private:

    vector<FileTask> files;

    unsigned nextNo;


  public:

    NameFiles();

    void reset();

    void rewind();

    size_t size();

    void set(
      const Options& options,
      const string& basename);

    bool next(FileTask& file);

    void print() const;
};
