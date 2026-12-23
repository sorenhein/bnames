/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <ostream>
#include <string>

using namespace std;


// The common layout of the report files that names writes:
//
//   # what the report is
//   # Made by names, and rewritten on each run.
//   # Each line: the format of a line
//
//   ## Section (n)
//   ...

void writeReportHead(
  ostream& out,
  const string& what,
  const string& each);

void writeReportSection(
  ostream& out,
  const string& heading);

// With the number of lines in it.
void writeReportSection(
  ostream& out,
  const string& heading,
  const size_t count);
