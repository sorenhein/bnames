/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string>
#include <string_view>

using namespace std;


// The WBF rankings, one per list, each a tag of the player file.

enum class RankingList : unsigned
{
  OPEN,
  MIXED,
  SENIOR,
  WOMEN
};

static const size_t NUM_RANKING_LISTS = 4;


// A player's place in one WBF ranking, as of its date:
//
//   WBF_OPEN 2025-12|41|WGM|1387.05|12.0
//
// date (YYYY-MM) | rank | title | MP | PP.  Ranks are shared by tied
// players.  The title may be empty; it is one of WGM, WLM, WIM, WM
// (open, mixed and women's lists) or SGM, SLM, SIM, SM (senior list).
// MP (masterpoints) and PP (placing points) are non-negative decimals,
// kept as written as well.  A default WBFRanking is empty: the player
// is not in that list.

class WBFRanking
{
  private:

    unsigned rankYear = 0;
    unsigned rankMonth = 0;
    unsigned rankNo = 0;
    string rankTitle;
    string mpText;
    string ppText;
    double mpValue = 0.;
    double ppValue = 0.;


  public:

    // From the value of the tag for this list.  On failure, error says
    // why and the ranking is unchanged.
    bool set(
      const string_view value,
      const RankingList list,
      string& error);

    bool empty() const;

    unsigned year() const;
    unsigned month() const;
    unsigned rank() const;
    const string& title() const;
    double mp() const;
    double pp() const;

    // As in the player file, without the tag, or empty.
    string str() const;
};


// "WBF_OPEN" and so on.
const string& rankingTag(const RankingList list);
