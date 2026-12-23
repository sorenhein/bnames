/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <vector>

using namespace std;


// Data points about a player's strength, from different sources and
// years: masterpoints, ratings, ranks.  Each raw value is also put on
// two common scales among the players of the same source, measure and
// year, so that sources can be compared:
//
// - percentile: 0.00 for the weakest ranked player, 100.00 for the
//   strongest, with tied players sharing the middle of their ranks;
// - percent of the maximum: the value over the largest one, so the
//   strongest has 100.00.
//
// A value of 0 means unranked (e.g. a member who does not collect
// masterpoints, who may still be strong) and gets no place on the
// scales.

struct StrengthPoint
{
  string source;                // E.g. DEU, the country of the list
  string measure;               // E.g. MPcurrent, current masterpoints
  unsigned year = 0;            // Of the snapshot, or 0 if unknown
  double value = 0.;            // As in the source

  bool ranked = false;          // False until rankStrengths, or if 0
  double percentile = 0.;
  double percentOfMax = 0.;

  string str() const;
};


class PlayerStrength
{
  private:

    vector<StrengthPoint> pointList;


  public:

    void add(
      const string& source,
      const string& measure,
      const unsigned year,
      const double value);

    const vector<StrengthPoint>& points() const;

    // The point of this source, measure and year, or nullptr.
    StrengthPoint * find(
      const string& source,
      const string& measure,
      const unsigned year);

    // "MPcurrent 2025 8.39 (64.21%, 0.95% of max)", one per point.
    string str() const;
};


// Puts the points of this source, measure and year on the scales,
// among the players given.
void rankStrengths(
  vector<PlayerStrength *>& players,
  const string& source,
  const string& measure,
  const unsigned year);
