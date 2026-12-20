/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

class TagCodes;


// The tables that values in the tournament file are checked against.

struct Lookups
{
  const TagCodes& countries;            // countries.txt
  const TagCodes& organizations;        // organizations.txt
};
