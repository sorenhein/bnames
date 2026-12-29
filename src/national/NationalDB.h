/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "CountryFields.h"
#include "../playerdb/PlayerGender.h"
#include "../playerdb/PlayerName.h"
#include "../playerdb/PlayerStrength.h"
#include "../util/FileErrors.h"

using namespace std;

struct CountryTask;


// A file that the players refer to by key, e.g. clubs.txt: the first
// field is the key, the others are kept as text.
struct RefTable
{
  vector<FieldSpec> fields;
  unordered_map<string, vector<string>> rows;
};


// One player of a national list (players.txt of a country directory),
// as far as the list tells.  The fields are those of fields.txt:
//
//   ID       the member number of the national organization
//   ID_alt   another form of the same ID, as the WBF may write it
//            (India: 705399 for WB005399); found like the ID
//   rank     the position in a ranked list, 1 for the first; the
//            WBF file points to it with NBO_RANK
//   index    a unique number in a list without IDs, with no meaning
//            of strength (e.g. sorted by name); the WBF file points to
//            it with NBO_INDEX
//   Last     the surname, capitalized (Müller) or in capitals, with
//            particles in lower case (von Klitzing)
//   First    the given names, maybe with particles after them
//            (Antje von); titles before them are also taken out
//   Title    title words such as Dr. or Prof. Dr. med. (PlayerTitle)
//   Gender   M, F or ? (uncertain)
//   clubs    keys of the clubs file, separated by commas
//   BBO      handles on Bridge Base Online, separated by '/' if a
//            player has several; not case-sensitive
//   strength_title  a title of strength in the national system, such
//            as a masterpoint grade (e.g. BLM); empty if none
//   MPcurrent  current masterpoints, which seem to be a sliding
//            window that tapers off into the past; 0 if not collected
//   rating   a rating, a measure of its own that may not grow linearly
//            with masterpoints; kept apart from them

class NationalPlayer
{
  friend class NationalDB;

  private:

    string playerID;
    string playerIDAlt;                 // Empty if there is no field
    unsigned playerRank = 0;            // 0 if there is no field
    unsigned playerIndex = 0;           // 0 if there is no field
    PlayerName playerName;
    PlayerGender playerGender;          // Empty if there is no field
    vector<string> playerClubs;
    vector<string> playerBBO;
    string playerStrengthTitle;
    PlayerStrength playerStrength;
    size_t playerLineNo = 0;


  public:

    const string& id() const;
    unsigned rank() const;
    unsigned index() const;
    const PlayerName& name() const;
    const PlayerGender& gender() const;
    const vector<string>& clubs() const;
    const vector<string>& bbo() const;
    const string& strengthTitle() const;
    const PlayerStrength& strength() const;
    size_t lineNo() const;
};


// A line of a national file that could not be read as it is.
struct Irregularity
{
  string file;                  // E.g. players.txt
  size_t lineNo = 0;
  string kind;                  // E.g. "Bad given name"
  string detail;                // E.g. the word
  string line;                  // As in the file
};


// The players of one country's list, in the order of the file.
// Problems with fields.txt are reported as errors; lines of the data
// files that cannot be read as they are become irregularities, which
// can be written to a file for editing.  A player with an irregular
// name is kept, without the name.

class NationalDB
{
  private:

    string country;                     // Three-letter code, e.g. DEU
    string dirName;                     // E.g. germany

    vector<NationalPlayer> playerList;
    unordered_map<string, size_t> byID;      // Without leading zeros
    unordered_map<unsigned, size_t> byRank;
    unordered_map<unsigned, size_t> byIndex;
    unordered_map<string, size_t> byBBO;     // Lower-case handle

    // The files the fields refer to, by file name.
    map<string, RefTable> tables;

    unsigned numErrors = 0;             // In fields.txt
    vector<Irregularity> irregularities;

    void note(
      const string& file,
      const size_t lineNo,
      const string& kind,
      const string& detail,
      const string_view line);

    bool readTable(
      const string& dir,
      const string& file,
      const CountryFields& fields);

    // Fills player from the fields of one line.  False on an error,
    // which is reported.
    bool readPlayer(
      const vector<FieldSpec>& specs,
      const vector<string_view>& values,
      NationalPlayer& player,
      const string_view line);


    // Each field known, and the files they refer to read.
    bool checkFields(
      const vector<FieldSpec>& specs,
      const CountryFields& fields,
      const string& dir,
      FileErrors& ferr);

    // False if the file cannot be read.
    bool readPlayers(
      const string& fname,
      const vector<FieldSpec>& specs);

    // The strength measures on common scales.
    void rankAll(const vector<FieldSpec>& specs);


  public:

    // The fields that players.txt may have.
    static bool knownField(const string& name);

    // False on errors, which are reported (the players read are kept).
    bool read(
      const CountryTask& task,
      const string& countryCode);

    size_t size() const;

    const vector<NationalPlayer>& players() const;

    // nullptr if there is no such ID.  Leading zeros do not count,
    // also after the letters of an ID such as WB005399.
    const NationalPlayer * find(const string& id) const;

    // By the rank field, nullptr if there is no such rank.
    const NationalPlayer * findRank(const unsigned rank) const;

    // By the index field, nullptr if there is no such index.
    const NationalPlayer * findIndex(const unsigned index) const;

    unsigned errorCount() const;

    size_t irregularCount() const;

    // The irregularities by kind, the most frequent first, each line as
    //   file:line | detail | the line
    bool writeIrregular(const string& fname) const;

    // Counts of names, titles, clubs and ranked players.
    string summary() const;
};
