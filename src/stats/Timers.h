/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <chrono>
#include <vector>

#include "Timer.h"

using namespace std;


enum TimerFunction
{
  BRIDGE_TIMER_READ = 0,
  BRIDGE_TIMER_WRITE = 1,
  BRIDGE_TIMER_SIZE = 2
};



class Timers
{
  private:

    Timer timer[BRIDGE_TIMER_SIZE];


    void findActive(vector<unsigned>& active) const;

    string strTable(
      const string& header,
      const double table[],
      const vector<unsigned>& active,
      const int prec = 1) const;


  public:

    Timers();

    void reset();

    void start(const TimerFunction fnc);

    void stop(const TimerFunction fnc);

    void operator += (const Timers& timers2);

    string str(const unsigned numThreads = 1) const;
};
