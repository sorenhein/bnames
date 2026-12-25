/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <filesystem>

using namespace std;

struct Options;
class TagCodes;
class FileErrors;


// Scraped tournament results under DIR_RESULTS, laid out as
//   origin/tournament/year/stage/names.txt
// e.g. WBF/Bermuda Bowl/2019/RR/names.txt.  Each line of names.txt is
//   number|name|team
// where the team may be empty.  The number is in the origin's own list
// (WBF for WBF, POL for Poland, DEU for Germany) unless it starts with
// another country's code, e.g. NLD5000.  WBF numbers may also come as
// EBL, the same numbers.
//
// All of it is also kept in FILE_ALL_NAMES, which is read instead of
// the tree unless the tree has changed since.  Its first line is a
// signature of the tree: the stage directories with the size and time
// of each names.txt.  A change is any difference, not a newer time, as
// the clock may jump (as under WSL).  Then each node is a line
// origin|tournament|year|stage, followed by its names as
// "WBF 12345|name|team", and a blank line.

struct ResultName
{
  string code;                        // WBF, POL, DEU, NLD...
  string number;                      // 12345, or e.g. DVR014 for ITA
  string name;                        // As written
  string team;                        // As written, may be empty

  string str() const;                 // As in FILE_ALL_NAMES

  // The WBF number, if the code is WBF (or EBL, the same numbers) and
  // the number is one.
  bool wbf(unsigned& value) const;
};


struct ResultNode
{
  string origin;                      // WBF, Poland, Germany...
  string tournament;                  // Directory name
  string year;                        // 2019, 2016-17
  string stage;                       // RR, SF, 1. BL...
  vector<ResultName> names;

  string header() const;              // As in FILE_ALL_NAMES
};


class ResultsDB
{
  private:

    vector<ResultNode> nodes;
    size_t numNames = 0;
    bool fromTree = false;

    // The stage directories under dir, sorted, and the signature of
    // the tree.
    static void scanTree(
      const filesystem::path& dir,
      vector<filesystem::path>& stageDirs,
      string& signature);

    // True if fname exists and starts with this signature.
    static bool hasSignature(
      const string& fname,
      const string& signature);

    bool readTree(
      const filesystem::path& dir,
      const vector<filesystem::path>& stageDirs,
      const TagCodes& countries,
      FileErrors& errors,
      FileErrors& warnings);

    void readNamesFile(
      const filesystem::path& file,
      const string& where,
      const string& originCode,
      const TagCodes& countries,
      ResultNode& node,
      FileErrors& errors);

    bool readAllNames(
      const string& fname,
      FileErrors& errors);

    bool writeAllNames(
      const string& fname,
      const string& signature) const;


  public:

    // Reads FILE_ALL_NAMES, or the tree under DIR_RESULTS if it has
    // changed, and then rewrites FILE_ALL_NAMES unless the tree had
    // errors.  False if anything was reported as an error.
    bool read(
      const Options& options,
      const TagCodes& countries);

    size_t size() const;

    size_t sizeNames() const;

    // True if the last read came from the tree, not FILE_ALL_NAMES.
    bool readFromTree() const;

    const vector<ResultNode>& list() const;
};
