/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#pragma once

#include <filesystem>
#include <string>

using namespace std;

string lowerAscii(const string& s);

string upperAscii(const string& s);

string trimmed(const string& s);

string toUtf8(const filesystem::path& p);

string unquote(const string& s);
