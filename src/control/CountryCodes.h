/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <unordered_map>
#include <filesystem>

using namespace std;


class CountryCodes
{
  private:

    unordered_map<string, string> codeToNameMap;
    unordered_map<string, string> nameToCodeMap;

  public:

    // Returns false if the file can't be opened.
    bool load(const filesystem::path& file);

    // Both return "" if not found.  Lookups ignore case (ASCII).
    string codeToName(const string& code) const;
    string nameToCode(const string& name) const;

    bool hasCode(const string& code) const;
    bool hasName(const string& name) const;

    size_t size() const;
};

extern CountryCodes countryCodes;
