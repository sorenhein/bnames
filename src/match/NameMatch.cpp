/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <regex>
#include <unordered_map>
#include <unordered_set>

#include "NameMatch.h"
#include "../playerdb/PlayerName.h"
#include "../util/EditDistance.h"
#include "../util/Fold.h"
#include "../util/utils.h"


namespace
{
  // How close two keys are.
  enum class Level
  {
    SAME,
    SLIGHT,                     // ue for u, or one typo in a long word
    CLOSE,                      // More typos, or one in a short word
    DIFFERENT
  };

  const unordered_set<string_view> SUFFIX_KEYS =
  {
    "jr", "sr", "ii", "iii", "iv"
  };


  // Particles that may come last in the other name, to go before the
  // surname: AVOSSA Mario D' for Mario D'AVOSSA.
  const unordered_set<string_view> PARTICLE_KEYS =
  {
    "a", "af", "al", "ben", "bin", "da", "das", "de", "del", "della",
    "den", "der", "des", "di", "do", "dos", "du", "el", "het", "la", "le",
    "op", "te", "ten", "ter", "van", "von", "zu"
  };

  // Spellings of Muhammad: Mohamed, Mohammed, Muhammad...
  const regex MUHAMMAD("^m[ou]h+[aeo]m+[aeo]d$");


  // Given names that are the same name, as keys.  A match within a
  // group is exact, with no distance.
  const vector<vector<string>> GIVEN_ALIASES =
  {
    {"elisabeth", "elizabeth"},
    {"alexander", "alexandre", "aleksandar", "alexandar"},
    {"nikolai", "nikolay"},
    {"agata", "agatha"},
    {"sergei", "sergey"},
    {"paolo", "paulo"},
    {"nicolas", "nicholas"},
    {"isabella", "isabelle"},
    {"pavel", "pawel"},
    {"christian", "cristian"},
    {"sasha", "sascha"},
    {"stephen", "steven"},
    {"niklas", "nicklas"},
    {"eric", "erick"},
    {"ann", "anne"},
    {"rumen", "roumen"},
    {"rosen", "rossen"},
    {"hussein", "hussain"},
    {"edoardo", "eduardo"}
  };


  // The same given name, or two names of one alias group.
  bool sameGiven(
    const string& a,
    const string& b)
  {
    if (a == b)
      return true;

    if (regex_match(a, MUHAMMAD) && regex_match(b, MUHAMMAD))
      return true;

    static const unordered_map<string, size_t> group = []()
    {
      unordered_map<string, size_t> m;
      for (size_t i = 0; i < GIVEN_ALIASES.size(); i++)
        for (const auto& key: GIVEN_ALIASES[i])
          m[key] = i;
      return m;
    }();

    const auto ia = group.find(a);
    const auto ib = group.find(b);
    return ia != group.end() && ib != group.end() &&
      ia->second == ib->second;
  }



  // Common abbreviations of given names: Md for Muhammad, Ma. for
  // Maria.
  bool isKnownAbbreviation(
    const string& abbr,
    const string& key)
  {
    if (abbr == "md" || abbr == "mohd" || abbr == "muhd")
      return regex_match(key, MUHAMMAD);
    if (abbr == "ma")
      return key == "maria";
    return false;
  }


  string inQuotes(const string& s)
  {
    return "'" + s + "'";
  }


  // ae, oe and ue as a, o and u, as the EBL file writes Scandinavian
  // names (BACKSTROM) but not German ones (MUELLER).
  string loosened(const string& key)
  {
    string out;
    out.reserve(key.size());
    for (size_t i = 0; i < key.size(); i++)
    {
      out += key[i];
      if (i + 1 < key.size() && key[i+1] == 'e' &&
          (key[i] == 'a' || key[i] == 'o' || key[i] == 'u'))
        i++;
    }
    return out;
  }


  // More edits are allowed in longer words, none in very short ones,
  // where one letter makes a different name (LI, LU).
  unsigned allowedEdits(const size_t len)
  {
    if (len <= 3)
      return 0;
    else if (len <= 6)
      return 1;
    else
      return 2;
  }


  // One typo in a word of at least this many letters is slight.
  const size_t SLIGHT_LENGTH = 5;

  // dist is the number of edits, and ue for u counts as one.
  Level compareKeys(
    const string& a,
    const string& b,
    unsigned& dist)
  {
    dist = 0;
    if (a == b)
      return Level::SAME;

    const string la = loosened(a);
    const string lb = loosened(b);
    if (la == lb)
    {
      dist = 1;
      return Level::SLIGHT;
    }

    const size_t len = min(la.size(), lb.size());
    const unsigned allowed = allowedEdits(len);
    if (allowed == 0)
      return Level::DIFFERENT;

    dist = editDistance(la, lb, allowed);
    if (dist > allowed)
      return Level::DIFFERENT;
    return (dist == 1 && len >= SLIGHT_LENGTH ? Level::SLIGHT : Level::CLOSE);
  }


  Level compareKeys(
    const string& a,
    const string& b)
  {
    unsigned dist;
    return compareKeys(a, b, dist);
  }


  // True if the letters of abbr appear in order in key, starting with
  // the first: "md" in "muhammed", "ma" in "maria".
  bool isAbbreviation(
    const string& abbr,
    const string& key)
  {
    if (abbr.empty() || key.empty() || abbr[0] != key[0])
      return false;

    size_t k = 0;
    for (const char c: abbr)
    {
      k = key.find(c, k);
      if (k == string::npos)
        return false;
      k++;
    }
    return true;
  }


  // A shortened given name: Judi for Judith, Chris for Christoffer.
  bool isShortForm(
    const string& a,
    const string& b)
  {
    const string& s = (a.size() <= b.size() ? a : b);
    const string& l = (a.size() <= b.size() ? b : a);
    return s.size() >= 3 && s.size() < l.size() &&
      l.compare(0, s.size(), s) == 0;
  }


  // A word of the other name.
  struct Word
  {
    string text;                // As written
    string key;                 // Folded
    vector<string> pieces;      // Keys of its hyphen pieces, if several
    bool caps = false;          // All letters in capitals
    bool abbrev = false;        // Ends with a dot, e.g. Md.
  };


  void makeWord(
    const string_view token,
    Word& w)
  {
    w.text = string(token);
    foldKey(token, w.key);

    if (token.find('-') != string_view::npos)
    {
      vector<string> parts;
      splitTrimmed(w.text, "-", parts);
      for (const auto& p: parts)
      {
        string key;
        foldKey(p, key);
        if (! key.empty())
          w.pieces.push_back(key);
      }
      if (w.pieces.size() < 2)
        w.pieces.clear();
    }

    u32string cps;
    decodeText(token, cps);
    unsigned upper = 0, lower = 0;
    for (const char32_t cp: cps)
    {
      CharInfo info;
      if (! charInfo(cp, info))
        continue;
      if (info.kind == CharKind::UPPER)
        upper++;
      else if (info.kind == CharKind::LOWER)
        lower++;
    }
    w.caps = (upper >= 2 && lower == 0);
    w.abbrev = (token.back() == '.' && w.key.size() >= 2);
  }


  // A surname as it might be written: all of it, without particles,
  // or a run of its words or of the pieces of a hyphenated word.
  // Worse forms have a higher penalty.
  struct SurnameForm
  {
    string key;
    unsigned penalty;
    string note;
  };


  // An EBL given name, or an alternative from brackets.
  struct Given
  {
    const NamePart * part;
    bool alternative;
    bool used = false;
  };


  class Matcher
  {
    private:

      const PlayerName& ebl;
      vector<Word> words;
      NameMatch match;
      bool close = false;

      vector<Given> given;
      vector<const NamePart *> surnameParts;

      // The run of other words that is the surname.
      size_t begin = 0;
      size_t end = 0;
      const SurnameForm * form = nullptr;
      vector<SurnameForm> forms;

      vector<string> extra;
      bool particleFound = false;
      unsigned alternativesUsed = 0;

      // A given name or a nickname in brackets matched exactly.
      bool givenExact = false;

      // A given name matched by more than an initial, maybe with typos.
      bool givenMatched = false;


      void note(const string& s)
      {
        match.notes.push_back(s);
      }


      string surnameText() const
      {
        string s;
        for (const NamePart * p: surnameParts)
          s += (s.empty() ? "" : " ") + p->text;
        return s;
      }


      string wordsText(
        const size_t b,
        const size_t e) const
      {
        string s;
        for (size_t i = b; i < e; i++)
          s += (s.empty() ? "" : " ") + words[i].text;
        return s;
      }


      void makeForms()
      {
        const string full = ebl.surnameKey(true);
        const string core = ebl.surnameKey(false);
        forms.push_back({full, 0, ""});
        if (core != full)
          forms.push_back({core, 1, "particles missing"});

        // Runs of surname words, for double surnames (CABANNE MARTINEZ,
        // VYDT DE GRAVE), not ending on a particle.
        const size_t n = surnameParts.size();
        for (size_t a = 0; a < n; a++)
        {
          string key;
          for (size_t b = a; b < n; b++)
          {
            key += surnameParts[b]->key;
            if ((a == 0 && b + 1 == n) ||
                surnameParts[b]->role == NameRole::PARTICLE)
              continue;
            forms.push_back({key, 2, "only part of the surname"});
          }
        }

        // Pieces of hyphenated surname words (KULOVIC-PROBST).
        for (const NamePart * p: surnameParts)
        {
          if (p->text.find('-') == string::npos)
            continue;

          vector<string> pieces;
          splitTrimmed(p->text, "-", pieces);
          for (const auto& piece: pieces)
          {
            string key;
            foldKey(piece, key);
            if (! key.empty())
              forms.push_back({key, 2, "only part of the surname"});
          }
        }
      }


      // The best run of other words for the surname: the closest, then
      // the best form, then at an end of the name, then the longest.
      bool findSurname()
      {
        const size_t n = words.size();
        bool found = false;
        Level bestLevel = Level::DIFFERENT;
        unsigned bestDist = 0;
        unsigned bestPenalty = 0;
        size_t bestLen = 0;

        auto consider = [&](
          const size_t i,
          const size_t j,
          const string& key,
          const unsigned extraPenalty)
        {
          const unsigned where = (i == 0 || j == n ? 0 : 1);
          for (const auto& f: forms)
          {
            unsigned dist;
            const Level lv = compareKeys(f.key, key, dist);
            if (lv == Level::DIFFERENT)
              continue;

            const unsigned penalty = 2 * (f.penalty + extraPenalty) + where;
            if (! found ||
                lv < bestLevel ||
                (lv == bestLevel && penalty < bestPenalty) ||
                (lv == bestLevel && penalty == bestPenalty &&
                  j - i > bestLen))
            {
              found = true;
              bestLevel = lv;
              bestDist = dist;
              bestPenalty = penalty;
              bestLen = j - i;
              begin = i;
              end = j;
              form = &f;
            }
          }
        };

        for (size_t i = 0; i < n; i++)
        {
          string key;
          for (size_t j = i + 1; j <= n; j++)
          {
            key += words[j-1].key;
            consider(i, j, key, 0);
          }

          // A piece of a hyphenated word (KREGLEWSKA-WNUK).
          for (const auto& piece: words[i].pieces)
            consider(i, i + 1, piece, 2);
        }

        if (found)
        {
          match.distance += bestDist;
          if (bestLevel == Level::CLOSE)
            close = true;
        }
        return found;
      }


      // Neighbors in capitals are more of the surname (COVILL GULLBERG),
      // if the name has words that are not in capitals.
      void extendSurname()
      {
        bool anyLower = false;
        for (const auto& w: words)
          if (! w.caps)
            anyLower = true;
        if (! anyLower)
          return;

        // Not over a given name in capitals (SUNDERRAM Srinivasan).
        auto isGiven = [this](const Word& w)
        {
          for (const auto& g: given)
            if (compareKeys(g.part->key, w.key) != Level::DIFFERENT)
              return true;
          return false;
        };

        const size_t b0 = begin, e0 = end;
        // Nor over a suffix (GREENBERG JR Ari David).
        auto stop = [&](const Word& w)
        {
          return ! w.caps || isGiven(w) || SUFFIX_KEYS.count(w.key);
        };
        while (begin > 0 && ! stop(words[begin-1]))
          begin--;
        while (end < words.size() && ! stop(words[end]))
          end++;

        if (begin != b0 || end != e0)
          note("longer surname " + inQuotes(wordsText(begin, end)));
      }


      bool useGiven(
        Given& g,
        const string& how)
      {
        g.used = true;
        if (g.part->role == NameRole::GIVEN)
          givenMatched = true;
        if (g.alternative)
          alternativesUsed++;
        if (! how.empty())
          note(how);
        return true;
      }


      // Matches rest[k], and maybe rest[k+1] with it, to the EBL given
      // names, best first.  Sets taken to the number of words used.
      bool matchGiven(
        const vector<Word>& rest,
        const size_t k,
        size_t& taken)
      {
        const Word& w = rest[k];
        taken = 1;

        // A nickname in brackets is as good as a given name: Tony for
        // Anthony (Tony).
        for (const bool alt: {false, true})
          for (auto& g: given)
            if (! g.used && g.alternative == alt &&
                g.part->role == NameRole::GIVEN &&
                sameGiven(g.part->key, w.key))
            {
              givenExact = true;
              return useGiven(g, "");
            }

        for (auto& g: given)
          if (! g.used && ! g.alternative && g.part->key == w.key)
            return useGiven(g, "");

        for (auto& g: given)
          if (! g.used && g.part->role == NameRole::GIVEN &&
              isKnownAbbreviation(w.key, g.part->key))
            return useGiven(g, "");

        if (matchRunOfGiven(w))
          return true;

        for (auto& g: given)
        {
          if (g.used || g.alternative)
            continue;

          const string& gk = g.part->key;
          if (w.key.size() == 1 && g.part->role == NameRole::GIVEN &&
              gk.front() == w.key.front())
          {
            // OK, but not as good as the full name: counted, no note.
            const bool before = givenMatched;
            useGiven(g, "");
            givenMatched = before;
            match.initials++;
            return true;
          }

          if (g.part->role == NameRole::INITIAL && w.key.size() > 1 &&
              w.key.front() == gk.front())
          {
            match.initials++;
            return useGiven(g, "");
          }
        }

        // "Jean Charles" for Jean-Charles, exactly.
        if (k + 1 < rest.size())
        {
          const string joined = w.key + rest[k+1].key;
          for (auto& g: given)
          {
            if (g.used || g.alternative)
              continue;

            // Carol Anne for Carol-Ann: the pieces, maybe as aliases.
            vector<string> pieces;
            splitTrimmed(g.part->text, "-", pieces);
            string p0, p1;
            if (pieces.size() == 2)
            {
              foldKey(pieces[0], p0);
              foldKey(pieces[1], p1);
            }
            const bool hyphen = (pieces.size() == 2 &&
              sameGiven(p0, w.key) && sameGiven(p1, rest[k+1].key));

            if (! hyphen && g.part->key != joined)
              continue;
            taken = 2;
            if (hyphen)
            {
              givenExact = true;
              return useGiven(g, "");
            }
            return useGiven(g, inQuotes(w.text + " " + rest[k+1].text) +
              " for " + inQuotes(g.part->text));
          }
        }

        for (auto& g: given)
        {
          if (g.used || g.part->role == NameRole::INITIAL)
            continue;
          if (w.abbrev && isAbbreviation(w.key, g.part->key))
            return useGiven(g, "abbreviation " + inQuotes(w.text) +
              " for " + inQuotes(g.part->text));
          if (isShortForm(w.key, g.part->key))
            return useGiven(g, "short form " + inQuotes(w.text) +
              " for " + inQuotes(g.part->text));
        }

        for (auto& g: given)
        {
          if (g.used || g.part->role == NameRole::INITIAL)
            continue;
          unsigned dist;
          const Level lv = compareKeys(g.part->key, w.key, dist);
          if (lv == Level::DIFFERENT || lv == Level::SAME)
            continue;

          match.distance += dist;
          if (lv == Level::SLIGHT)
          {
            // Not worth a note, and as good as an exact given name.
            if (g.part->role == NameRole::GIVEN)
              givenExact = true;
            return useGiven(g, "");
          }

          close = true;
          return useGiven(g, "given name " + inQuotes(w.text) + " ~ " +
            inQuotes(g.part->text));
        }

        // A surname word or particle elsewhere: GROOT Niels de.
        for (const NamePart * p: surnameParts)
        {
          if (p->key != w.key)
            continue;
          // A particle after the given names (GROOT Niels de for Niels
          // DE GROOT), or a surname word not in capitals (SILVA Artur
          // Santos for Artur SANTOS SILVA), is the same name.
          if (p->role == NameRole::PARTICLE)
            particleFound = true;
          return true;
        }

        return false;
      }


      // One word for several EBL names: ATM for A. T. M., Jeanpaul
      // for Jean Paul.
      bool matchRunOfGiven(const Word& w)
      {
        for (size_t a = 0; a < given.size(); a++)
        {
          string key, text;
          bool allInitials = true;
          for (size_t b = a; b < given.size(); b++)
          {
            const Given& g = given[b];
            if (g.used || g.alternative)
              break;

            const bool initial = (g.part->role == NameRole::INITIAL);
            if (! initial)
              allInitials = false;
            key += (initial ? g.part->key.substr(0, 1) : g.part->key);
            text += (text.empty() ? "" : " ") + g.part->text;

            if (b > a && key == w.key)
            {
              for (size_t c = a; c <= b; c++)
                given[c].used = true;
              // KR for K. R., Jean-Charles for Jean Charles.
              const bool hyphen = (w.pieces.size() == b - a + 1);
              if (hyphen)
                givenExact = true;
              if (! allInitials && ! hyphen)
                note(inQuotes(w.text) + " for " + inQuotes(text));
              return true;
            }
            if (key.size() >= w.key.size())
              break;
          }
        }
        return false;
      }


      void matchRest()
      {
        vector<Word> rest;
        for (size_t i = 0; i < words.size(); i++)
        {
          if (i >= begin && i < end)
            continue;
          // Jr., JR, Sr. and III on either side are fine.
          if (SUFFIX_KEYS.count(words[i].key))
            continue;
          rest.push_back(words[i]);
        }

        size_t k = 0;
        while (k < rest.size())
        {
          size_t taken;
          if (matchGiven(rest, k, taken))
            k += taken;
          else
          {
            extra.push_back(rest[k].text);
            k++;
          }
        }

        if (rest.empty() && ! given.empty() && ! ebl.givenUnknown())
          note("no given names");
      }


      void grade()
      {
        // An alternative stands in for the given name it belongs to.
        vector<string> missing;
        unsigned covered = alternativesUsed;
        for (const auto& g: given)
        {
          if (g.used || g.alternative)
            continue;
          if (covered > 0)
            covered--;
          else
            missing.push_back(g.part->text);
        }

        const bool noRest = (find(match.notes.begin(), match.notes.end(),
          "no given names") != match.notes.end());

        if (! extra.empty() && ! missing.empty())
        {
          string e, m;
          for (const auto& s: extra)
            e += (e.empty() ? "" : " ") + s;
          for (const auto& s: missing)
            m += (m.empty() ? "" : " ") + s;
          note("given names " + inQuotes(e) + " vs " + inQuotes(m));
          match.grade = MatchGrade::MISMATCH;
          return;
        }

        for (const auto& s: extra)
          note("extra given name " + inQuotes(s));
        // One given name that matches is enough: John for John Henry.
        if (! noRest && ! givenExact)
          for (const auto& s: missing)
            note("given name " + inQuotes(s) + " missing");

        if (close)
          match.grade = MatchGrade::FUZZY;
        else if (! match.notes.empty())
          match.grade = MatchGrade::COMPATIBLE;
        else
          match.grade = MatchGrade::EXACT;
      }


    public:

      Matcher(
        const PlayerName& eblName,
        const string_view other):
        ebl(eblName)
      {
        vector<string_view> tokens;
        splitWords(other, tokens);
        for (const auto& token: tokens)
        {
          Word w;
          makeWord(token, w);
          if (! w.key.empty())
            words.push_back(move(w));
        }

        // A particle last, after the given names, goes before the
        // surname at the start: AVOSSA Mario D', GROOT Niels de.
        if (words.size() >= 3 && words.front().caps)
        {
          const Word& last = words.back();
          const bool apostrophe = (last.text.back() == '\'' ||
            last.text.ends_with("\u2019"));
          if (apostrophe || PARTICLE_KEYS.count(last.key))
          {
            Word w = move(words.back());
            words.pop_back();
            words.insert(words.begin(), move(w));
          }
        }

        for (const auto& part: ebl.getParts())
        {
          if (part.role == NameRole::GIVEN || part.role == NameRole::INITIAL)
            given.push_back({&part, false});
          else
            surnameParts.push_back(&part);
        }
        for (const auto& part: ebl.getAlternatives())
          given.push_back({&part, true});
      }


      NameMatch run()
      {
        if (words.empty())
        {
          note("empty name");
          return match;
        }

        makeForms();
        if (! findSurname())
        {
          note("surname not found");
          return match;
        }

        const size_t formAt = (close ? 1 : 0);
        if (close)
          note("surname " + inQuotes(wordsText(begin, end)) + " ~ " +
            inQuotes(surnameText()));
        extendSurname();
        matchRest();

        // Part of the surname is enough with a given name that matches.
        // The particles may be after the given names: GROOT Niels de.
        if (! form->note.empty() &&
            ! (form->note == "only part of the surname" && givenExact) &&
            ! (form->note == "particles missing" &&
              (particleFound || givenMatched)))
          match.notes.insert(match.notes.begin() + formAt,
            form->note);
        grade();
        return match;
      }
  };
}


string gradeStr(const MatchGrade grade)
{
  switch (grade)
  {
    case MatchGrade::EXACT: return "exact";
    case MatchGrade::COMPATIBLE: return "compatible";
    case MatchGrade::FUZZY: return "fuzzy";
    default: return "mismatch";
  }
}


string NameMatch::gradeStr() const
{
  return ::gradeStr(grade);
}


string NameMatch::notesStr() const
{
  string s;
  for (const auto& note: notes)
    s += (s.empty() ? "" : "; ") + note;
  return s;
}


NameMatch compareNames(
  const PlayerName& ebl,
  const string_view other)
{
  Matcher matcher(ebl, other);
  return matcher.run();
}
