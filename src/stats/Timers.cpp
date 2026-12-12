/* 
   Part of BridgeData.

   Copyright (C) 2016-23 by Soren Hein.

   See LICENSE and README.
*/


#include <iostream>
#include <iomanip>
#include <sstream>

#include "Timers.h"


const string TimerName[]
{
  "Read",
  "Write",
};


Timers::Timers()
{
  Timers::reset();
}


void Timers::reset()
{
  for (unsigned fnc = 0; fnc < BRIDGE_TIMER_SIZE; fnc++)
    timer[fnc].reset();
}


void Timers::start(const TimerFunction fnc)
{
  timer[fnc].start();
}


void Timers::stop(const TimerFunction fnc)
{
  timer[fnc].stop();
}


void Timers::operator += (const Timers& timer2)
{
  for (unsigned fnc = 0; fnc < BRIDGE_TIMER_SIZE; fnc++)
    timer[fnc] += timer2.timer[fnc];
}


void Timers::findActive(vector<unsigned>& active) const
{
  for (unsigned fnc = 0; fnc < BRIDGE_TIMER_SIZE; fnc++)
  {
    bool flag = false;
    if (timer[fnc].no != 0)
    {
      flag = true;
      break;
    }
    if (flag)
      active.push_back(fnc);
  }
}


string Timers::strTable(
  const string& header,
  const double table[],
  const vector<unsigned>& active,
  const int prec) const
{
  stringstream ss;

  ss << setw(8) << left << header;
  for (auto &fnc: active)
    ss << setw(12) << right << TimerName[fnc];
  ss << "\n";


  for (auto &fnc: active)
  {
    if (table[fnc] == 0.)
      ss << setw(12) << right << "-";
    else
      ss << setw(12) << right << fixed << setprecision(prec) <<
        table[fnc];
  }
  ss << "\n";
  return ss.str() + "\n";
}


string Timers::str(const unsigned numThreads) const 
{
  double table[BRIDGE_TIMER_SIZE];
  double sum = 0.;
  for (unsigned fnc = 0; fnc < BRIDGE_TIMER_SIZE; fnc++)
    sum += timer[fnc].sum;

  if (sum == 0.)
    return "";

  vector<unsigned> active;
  Timers::findActive(active);

  for (unsigned fnc = 0; fnc < BRIDGE_TIMER_SIZE; fnc++)
      table[fnc] = 100. * timer[fnc].sum / sum;

  stringstream ss;

  ss << Timers::strTable("Sum %", table, active);

  for (unsigned fnc = 0; fnc < BRIDGE_TIMER_SIZE; fnc++)
  {
    if (timer[fnc].no == 0)
      table[fnc] = 0.;
    else
    {
      double avg = timer[fnc].sum / timer[fnc].no;
      table[fnc] = avg / 1000.;
    }
  }

  ss << Timers::strTable("Avg ms", table, active);

  ss << "Time spent in main functions: " <<
    fixed << setprecision(2) << sum / 1000000. << " seconds";
  if (numThreads > 1)
    ss << " (" << numThreads << " threads)";

  return ss.str() + "\n";
}

