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
#include "Tags/TagCodes.h"
#include "stats/Timer.h"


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

  TagCodes clubs;
  CountryTask cfiles;
  while (filesCountries.next(cfiles))
  {
    if (cfiles.dirCountry != "germany")
      continue;

    if (cfiles.fileClubs.empty())
      continue;

    clubs.load(cfiles.fileClubs, "|");
  }



  cout << "Time spent overall (elapsed): " << timer.str(2) << "\n";
}

