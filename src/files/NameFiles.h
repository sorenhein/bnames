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
  filesystem::path fileOrig;
  filesystem::path fileNames;
  filesystem::path basedir;
  filesystem::path stemNames;
};


class NameFiles
{
  private:

    vector<FileTask> files;

    unsigned nextNo;

    bool add(const filesystem::path& names);


  public:

    NameFiles();

    void reset();

    void rewind();

    size_t size();

    void set(const Options& options);

    bool next(FileTask& file);

    void print() const;
};
