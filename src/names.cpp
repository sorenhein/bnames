/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/


#include <iostream>
#include <thread>

#include "control/args.h"
#include "files/NameFiles.h"
#include "files/CountryFiles.h"
#include "playerdb/PlayerDB.h"
#include "tournamentdb/TournamentDB.h"
#include "results/ResultsDB.h"
#include "tags/TagCodes.h"
#include "stats/Timer.h"
#include "util/utils.h"


using namespace std;


int main(int argc, char * argv[])
{
  Options options;
  readArgs(argc, argv, options);

  NameFiles filesNames;
  CountryFiles filesCountries;

  Timer timer;
  timer.start();

  // Makes a list of all the names files and associated files there.
   filesNames.set(options);
   cout << "Made a names list of " << filesNames.size() << "\n";

  // TODO There may also be a supplement.txt file.
  filesCountries.set(options);
  cout << "Made a countries list of " << filesCountries.size() << "\n";

  timer.stop();

  // Three-letter country codes, with the directory under dirCountry
  // (may be empty), the display name as in the EBL file and the
  // prefix of WBF numbers (may be empty), nationalities such as Dutch
  // and other names, both separated by '|' (may be empty).
  TagCodes countries;
  if (options.fileTLC.setFlag)
    countries.load(options.fileTLC.name, ",",
      {"dir", "display", "wbf", "nationality", "aliases"},
      {"nationality", "aliases"});
  cout << "Read " << countries.size() << " country codes\n";

  CountryTask ctask;
  while (filesCountries.next(ctask))
  {
    if (countries.code("dir", toUtf8(ctask.dirCountry)).empty())
      cout << "No country code for directory " << 
        toUtf8(ctask.dirCountry) << "\n";
  }
  filesCountries.rewind();

  // Reads the EBL player file into a hash keyed by EBL number.
  PlayerDB playerDB;
  Timer timerEBL;
  timerEBL.start();
  if (! playerDB.readEBL(options, countries))
    cout << "Errors reading the EBL file\n";
  timerEBL.stop();
  cout << "Read " << playerDB.size() << " EBL players in " <<
    timerEBL.str(3) << "\n";

  // ORGANIZATION codes for the tournaments.
  TagCodes organizations;
  if (options.fileOrganizations.setFlag)
    organizations.load(options.fileOrganizations.name, ",", {"name"});

  // Reads the tournaments, keyed by name and year, and their BBO files.
  TournamentDB tournamentDB;
  Timer timerResults;
  timerResults.start();
  if (! tournamentDB.readResults(options, {countries, organizations}))
    cout << "Errors reading the tournament file\n";
  timerResults.stop();
  cout << "Read " << tournamentDB.size() << " tournaments with " <<
    tournamentDB.sizeBBO() << " BBO files in " << 
    timerResults.str(3) << "\n";

  // Scraped results, from FILE_ALL_NAMES unless DIR_RESULTS has changed.
  ResultsDB resultsDB;
  Timer timerNames;
  timerNames.start();
  if (! resultsDB.read(options, countries))
    cout << "Errors reading the scraped results\n";
  timerNames.stop();
  cout << "Read " << resultsDB.size() << " result nodes with " <<
    resultsDB.sizeNames() << " names from " <<
    (resultsDB.readFromTree() ? "the result directories" :
      "the all-names file") << " in " << timerNames.str(3) << "\n";

  TagCodes clubs;
  CountryTask cfiles;
  while (filesCountries.next(cfiles))
  {
    if (cfiles.dirCountry != "germany")
      continue;

    if (cfiles.fileClubs.empty())
      continue;

    clubs.load(cfiles.fileClubs, "|", {"name"});
  }



  cout << "Time spent overall (elapsed): " << timer.str(2) << "\n";
}

