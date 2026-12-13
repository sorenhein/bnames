/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include "utils.h"

namespace fs = std::filesystem;


string lowerAscii(const string& s)
{
  string t = s;
  for (char& c : t)
  {
    if (c >= 'A' && c <= 'Z')
      c = static_cast<char>(c - 'A' + 'a');
  }
  return t;
}


string upperAscii(const string& s)
{
  string t = s;
  for (char& c : t)
  {
    if (c >= 'a' && c <= 'z')
      c = static_cast<char>(c - 'a' + 'A');
  }
  return t;
}


string trimmed(const string& s)
{
  const auto b = s.find_first_not_of(" \t\r\n");
  if (b == string::npos)
    return "";
  const auto e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}


string toUtf8(const fs::path& p)
{
  const auto u = p.u8string(); // std::u8string in C++20
  return string(reinterpret_cast<const char *>(u.data()), u.size());
}


string unquote(const string& s)
{
  if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
    return s.substr(1, s.size() - 2);
  return s;
}

