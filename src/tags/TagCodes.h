/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <filesystem>

using namespace std;


// A table keyed by a code, with any number of further fields per code.
// Each line of the file is code<sep>field1<sep>field2...
// The fields are named when loading, e.g. {"dir", "display"}, and can
// be addressed by name or by number (0 is the first field after the
// code).  A field may be empty, e.g. a country without a directory.
//
// A list field holds alternatives separated by '|', e.g. aliases
// "USA|United States".  Each alternative leads back to the code.
//
// Lookups from a code to a field return the value as written.
// Lookups from a field value back to the code ignore case (ASCII),
// as do lookups of the code itself.

class TagCodes
{
  private:

    vector<string> fieldNames;

    // Upper-case code -> field values.
    unordered_map<string, vector<string>> codeToFields;

    // Per field: lower-case value -> upper-case code.
    vector<unordered_map<string, string>> fieldToCode;

    // Returns fieldNames.size() if not found.
    size_t fieldIndex(const string& fieldName) const;


  public:

    // Returns false if the file can't be opened or names are bad.
    // listFields names the list fields, if any.
    bool load(
      const filesystem::path& file,
      const string& separator,
      const vector<string>& fieldNames,
      const vector<string>& listFields = {});

    // Both return "" if not found.
    string lookup(
      const string& code,
      const size_t field) const;

    string lookup(
      const string& code,
      const string& fieldName) const;

    // Returns "" if not found.
    string code(
      const size_t field,
      const string& value) const;

    string code(
      const string& fieldName,
      const string& value) const;

    // From the first of fieldNames where value is found.
    string codeInFields(
      const vector<string>& fieldNames,
      const string& value) const;

    bool hasCode(const string& code) const;

    size_t size() const;
};
