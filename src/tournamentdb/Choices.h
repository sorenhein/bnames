/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <string_view>

#include "../util/Choice.h"

using namespace std;


// The fixed lists of values of some tournament tags, in sort order.

struct FormNames
{
  static constexpr string_view names[] =
    {"Teams", "Pairs", "Individual", "Mixed"};
};
using Form = Choice<FormNames>;                 // FORM


struct ScoringNames
{
  static constexpr string_view names[] =
    {"IMP", "MP", "BAM", "Patton", "IAF"};
};
using Scoring = Choice<ScoringNames>;           // SCORING


struct ZoneNames
{
  static constexpr string_view names[] =
  {
    "World", "Europe", "Asia Pacific", "South Pacific", "South East Asia",
    "South America", "North America", "Central America and Caribbean",
    "African Zone", "Middle East", "Balkan", "Commonwealth"
  };
};
using Zone = Choice<ZoneNames>;                 // ZONE


struct OriginNames
{
  static constexpr string_view names[] =
  {
    "International", "Transnational", "National", "Regional",
    "Invitational", "Interclub", "Intercity", "Interprovince",
    "University", "Pro-Am", "Corporate"
  };
};
using Origin = Choice<OriginNames>;             // ORIGIN


struct MovementNames
{
  static constexpr string_view names[] =
    {"Round-robin", "Swiss", "Danish", "Goulash", "Barometer", "Triangle"};
};
using Movement = Choice<MovementNames>;         // MOVEMENT (of a stage)
