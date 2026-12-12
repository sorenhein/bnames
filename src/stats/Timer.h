/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <chrono>

using namespace std;

class Timers;


class Timer
{
  private:

    unsigned no;
    double sum;
    std::chrono::time_point<std::chrono::high_resolution_clock> begin;


  public:

    friend Timers;

    Timer();

    void reset();

    void start();

    void stop();

    void operator += (const Timer& timer2);

    string str(const int prec = 1) const;
};
