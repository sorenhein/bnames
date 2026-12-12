/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include "Options.h"


void usage(const char base[]);

void printOptions(const Options& options);

void readArgs(
  int argc,
  char * argv[],
  Options& options);
