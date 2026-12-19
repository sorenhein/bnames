/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

using namespace std;

class Options;


class PlayerDB
{
  private:

    unsigned no;
    double sum;
    std::chrono::time_point<std::chrono::high_resolution_clock> begin;


  public:

    PlayerDB();

    readEBL(const Options& options);
};
