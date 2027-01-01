/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

using namespace std;


// Input options.

struct FileOption
{
  bool setFlag;
  string name;
};

struct Options
{
  FileOption fileInput; // -i, --infile
  FileOption dirInput; // -I, --indir

  FileOption dirCountry; // -C, --countrydir

  FileOption nationals; // -c, --country: only these national lists

  FileOption fileWBF; // -e, --wbffile

  FileOption fileWBFNew; // -E, --wbfnew: new players, read after it

  FileOption fileResults; // Tournaments with their BBO numbers

  FileOption fileSkips; // BBO numbers to ignore in fileResults

  FileOption fileBBONames;

  FileOption fileTLC;

  FileOption fileOrganizations; // Tournament ORGANIZATION codes

  FileOption dirResults; // Scraped results: origin/tournament/year/stage

  FileOption fileAllNames; // All names.txt under dirResults in one file

  FileOption fileNameCheck; // Report of result names vs WBF numbers

  FileOption fileNewPlayers; // Unknown WBF numbers as wbf.txt blocks

  FileOption fileNewTeams; // The teams of those, with all their players

  FileOption fileNameSearch; // Result names searched without WBF numbers

  FileOption dirRankings; // The WBF rankings, matched to the WBF file

  FileOption tournamentGrep;

  bool writeFlag; // -w, --write
  bool statsFlag; // -s, --stats

  bool verbose1;
  bool verbose2;
  bool verbose3;
};
