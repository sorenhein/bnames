/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/


#include <iostream>
#include <thread>

#include "control/args.h"
#include "files/NameFiles.h"
#include "stats/Timer.h"


using namespace std;


int main(int argc, char * argv[])
{
  Options options;
  readArgs(argc, argv, options);

  NameFiles filesOrig, filesNames;

  Timer timer;
  timer.start();

  filesOrig.set(options, "orig.txt");
  cout << "Made an orig list of " << filesOrig.size() << "\n";

  filesNames.set(options, "names.txt");
  cout << "Made a names list of " << filesNames.size() << "\n";

  timer.stop();

  cout << "Time spent overall (elapsed): " << timer.str(2) << "\n";
}

