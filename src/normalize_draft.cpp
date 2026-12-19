#include <windows.h>
#include <string>
#pragma comment(lib, "Normaliz.lib")

static std::wstring widen(const std::string& s)
{
  if (s.empty())
    return std::wstring();
  const int n = MultiByteToWideChar(CP_UTF8, 0,
    s.data(), static_cast<int>(s.size()), nullptr, 0);
  std::wstring w(static_cast<size_t>(n), L'\0');
  MultiByteToWideChar(CP_UTF8, 0,
    s.data(), static_cast<int>(s.size()), w.data(), n);
  return w;
}

static std::string narrow(const std::wstring& w)
{
  if (w.empty())
    return std::string();
  const int n = WideCharToMultiByte(CP_UTF8, 0,
    w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
  std::string s(static_cast<size_t>(n), '\0');
  WideCharToMultiByte(CP_UTF8, 0,
    w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
  return s;
}

static void replaceAll(
  std::wstring& s, const std::wstring& from, const std::wstring& to)
{
  for (size_t pos = 0;
       (pos = s.find(from, pos)) != std::wstring::npos;
       pos += to.size())
    s.replace(pos, from.size(), to);
}

std::string foldKey(const std::string& utf8)
{
  std::wstring w = widen(utf8);
  if (w.empty())
    return std::string();

  // 1. Lowercase, so only lowercase letters need special handling below.
  std::wstring low(w.size(), L'\0');
  const int n = LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE,
    w.data(), static_cast<int>(w.size()),
    low.data(), static_cast<int>(low.size()), nullptr, nullptr, 0);
  low.resize(static_cast<size_t>(n));

  // 2. Letters that need an explicit rule (do this BEFORE decomposing,
  //    otherwise the umlaut is gone and ü can't become ue).
  replaceAll(low, L"\u00DF", L"ss");   // ß
  replaceAll(low, L"\u00E4", L"ae");   // ä
  replaceAll(low, L"\u00F6", L"oe");   // ö
  replaceAll(low, L"\u00FC", L"ue");   // ü
  replaceAll(low, L"\u00E6", L"ae");   // æ
  replaceAll(low, L"\u0153", L"oe");   // œ
  replaceAll(low, L"\u0142", L"l");    // ł
  replaceAll(low, L"\u00F8", L"o");    // ø
  replaceAll(low, L"\u0111", L"d");    // đ
  replaceAll(low, L"\u0131", L"i");    // dotless ı

  // 3. Decompose, then drop combining marks (é -> e, ą -> a, č -> c, ...).
  const int est = NormalizeString(NormalizationD, low.c_str(), -1, nullptr, 0);
  if (est <= 0)
    return narrow(low);

  std::wstring d(static_cast<size_t>(est), L'\0');
  const int got = NormalizeString(NormalizationD, low.c_str(), -1,
    d.data(), est);
  if (got <= 0)
    return narrow(low);
  d.resize(static_cast<size_t>(got) - 1);   // drop the terminating NUL

  std::wstring out;
  out.reserve(d.size());
  for (const wchar_t c : d)
  {
    if (c < 0x0300 || c > 0x036F)           // combining diacritical marks
      out.push_back(c);
  }
  return narrow(out);
}
