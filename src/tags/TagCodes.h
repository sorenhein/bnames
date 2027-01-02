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
// A plain field is kept for lookups from the code only: its values
// need not be unique, and code() does not find them.
//
// The last few fields may be optional: a line may leave them out (with
// their separators), and they are then empty.
//
// Lookups from a code to a field return the value as written.
// Lookups from a field value back to the code ignore case (ASCII),
// as do lookups of the code itself.

class TagCodes
{
  private:

    vector<string> fieldNames;

    // The number of trailing fields that a line may leave out.
    size_t numOptional = 0;

    // Upper-case code -> field values.
    unordered_map<string, vector<string>> codeToFields;

    // Per field: lower-case value -> upper-case code.
    vector<unordered_map<string, string>> fieldToCode;

    // Returns fieldNames.size() if not found.
    size_t fieldIndex(const string& fieldName) const;

    // One non-comment line: the code, then the fields.  where starts
    // each message, e.g. "countries.txt line 12".
    void addLine(
      const string& line,
      const string& sep,
      const vector<bool>& isList,
      const vector<bool>& isPlain,
      const string& where);

    // One non-empty value of field f, split into alternatives if it is
    // a list field.  Each alternative leads back to code.
    void addValue(
      const size_t f,
      const string& value,
      const bool isList,
      const string& code,
      const string& where);


  public:

    // Returns false if the file can't be opened or names are bad.
    // listFields names the list fields and plainFields the plain
    // ones, if any.  The last optional fields of fieldNames may be
    // left out of a line.
    bool load(
      const filesystem::path& file,
      const string& separator,
      const vector<string>& fieldNames,
      const vector<string>& listFields = {},
      const vector<string>& plainFields = {},
      const size_t optional = 0);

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

    // All codes, sorted.
    vector<string> codes() const;

    size_t size() const;
};
