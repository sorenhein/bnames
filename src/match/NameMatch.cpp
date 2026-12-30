/*
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

#include "GivenAlias.h"
#include "NameMatch.h"
#include "NameWord.h"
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

  // Particles that may come last in the other name, to go before the
  // surname: AVOSSA Mario D' for Mario D'AVOSSA.
  const unordered_set<string_view> PARTICLE_KEYS =
  {
    "a", "af", "al", "ben", "bin", "da", "das", "de", "del", "della",
    "den", "der", "des", "di", "do", "dos", "du", "el", "het", "la", "le",
    "op", "te", "ten", "ter", "van", "von", "zu"
  };

  // Common abbreviations of given names: Md for Muhammad, Ma. for
  // Maria.
  bool isKnownAbbreviation(
    const string& abbr,
    const string& key)
  {
    if (abbr == "md" || abbr == "mohd" || abbr == "muhd")
      return isMuhammad(key);
    if (abbr == "ma")
      return key == "maria";
    return false;
  }


  string inQuotes(const string& s)
  {
    return "'" + s + "'";
  }


  // ae, oe and ue as a, o and u, as the WBF file writes Scandinavian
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


  using Word = NameWord;


  // A surname as it might be written: all of it, without particles,
  // or a run of its words or of the pieces of a hyphenated word.
  // Worse forms have a higher penalty.
  struct SurnameForm
  {
    string key;
    unsigned penalty;
    string note;
  };


  // A WBF given name, or an alternative from brackets.
  struct Given
  {
    const NamePart * part;
    bool alternative;
    bool used = false;
  };


  class Matcher
  {
    private:

      const PlayerName& wbf;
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
        const string full = wbf.surnameKey(true);
        const string core = wbf.surnameKey(false);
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

        // Pieces of hyphenated surname words (KULOVIC-PROBST), but not
        // a particle alone: the Al of AL-ROOMI is not the Al of
        // Al-Hashemi.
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
            if (! key.empty() && ! PARTICLE_KEYS.count(key))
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

          // A piece of a hyphenated word (KREGLEWSKA-WNUK), not a
          // particle.
          for (const auto& piece: words[i].pieces)
            if (! PARTICLE_KEYS.count(piece))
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
          return ! w.caps || isGiven(w) || PlayerDynast::isKey(w.key);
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


      // The same given name: an alias (Alexandre for Alexander, Tony
      // for Anthony (Tony), as a nickname in brackets is as good as a
      // given name), the same key, or a known abbreviation (Md for
      // Muhammad).
      bool matchSameGiven(const Word& w)
      {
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

        return false;
      }


      // An initial for a given name, or a given name for an initial.
      bool matchInitial(const Word& w)
      {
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

          if (g.part->role == NameRole::INITIAL &&
              w.key.size() > gk.size() &&
              w.key.compare(0, gk.size(), gk) == 0)
          {
            match.initials++;
            return useGiven(g, "");
          }
        }
        return false;
      }


      // Two words for one given name: "Jean Charles" for Jean-Charles
      // run together, or Carol Anne for Carol-Ann piece by piece, maybe
      // as aliases.
      bool matchTwoWords(
        const vector<Word>& rest,
        const size_t k)
      {
        if (k + 1 >= rest.size())
          return false;

        const Word& w = rest[k];
        const Word& next = rest[k+1];
        const string joined = w.key + next.key;
        for (auto& g: given)
        {
          if (g.used || g.alternative)
            continue;

          vector<string> pieces;
          splitTrimmed(g.part->text, "-", pieces);
          string p0, p1;
          if (pieces.size() == 2)
          {
            foldKey(pieces[0], p0);
            foldKey(pieces[1], p1);
          }
          const bool hyphen = (pieces.size() == 2 &&
            sameGiven(p0, w.key) && sameGiven(p1, next.key));

          if (! hyphen && g.part->key != joined)
            continue;
          if (hyphen)
          {
            givenExact = true;
            return useGiven(g, "");
          }
          return useGiven(g, inQuotes(w.text + " " + next.text) +
            " for " + inQuotes(g.part->text));
        }
        return false;
      }


      // An abbreviation (Ma. for Maria) or a short form (Rob for
      // Robert).
      bool matchShortened(const Word& w)
      {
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
        return false;
      }


      // A given name with a few edits: slight ones are as good as exact.
      bool matchWithEdits(const Word& w)
      {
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
        return false;
      }


      // A surname word or particle elsewhere: GROOT Niels de.  A
      // particle after the given names (GROOT Niels de for Niels DE
      // GROOT), or a surname word not in capitals (SILVA Artur Santos
      // for Artur SANTOS SILVA), is the same name.
      bool matchSurnameWord(const Word& w)
      {
        for (const NamePart * p: surnameParts)
        {
          if (p->key != w.key)
            continue;
          if (p->role == NameRole::PARTICLE)
            particleFound = true;
          return true;
        }
        return false;
      }


      // Matches rest[k], and maybe rest[k+1] with it, to the WBF given
      // names, the best kind of match first.  Sets taken to the number
      // of words used.
      bool matchGiven(
        const vector<Word>& rest,
        const size_t k,
        size_t& taken)
      {
        const Word& w = rest[k];
        taken = 1;

        if (matchSameGiven(w) || matchRunOfGiven(w) || matchInitial(w))
          return true;

        if (matchTwoWords(rest, k))
        {
          taken = 2;
          return true;
        }

        return matchShortened(w) || matchWithEdits(w) ||
          matchSurnameWord(w);
      }


      // One word for several WBF names: ATM for A. T. M., Jeanpaul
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
          if (PlayerDynast::isKey(words[i].key))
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

        if (rest.empty() && ! given.empty() && ! wbf.givenUnknown())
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
        match.missing = static_cast<unsigned>(missing.size());
        match.partialSurname = (form->note == "only part of the surname");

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
        const PlayerName& wbfName,
        const string_view other):
        wbf(wbfName)
      {
        splitNameWords(other, words);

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

        for (const auto& part: wbf.getParts())
        {
          if (part.role == NameRole::GIVEN || part.role == NameRole::INITIAL)
            given.push_back({&part, false});
          else
            surnameParts.push_back(&part);
        }
        for (const auto& part: wbf.getAlternatives())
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

        bool anyCaps = false, anyLower = false, surnameCaps = false;
        for (size_t i = 0; i < words.size(); i++)
        {
          (words[i].caps ? anyCaps : anyLower) = true;
          if (i >= begin && i < end && words[i].caps)
            surnameCaps = true;
        }
        match.caseMismatch = anyCaps && anyLower && ! surnameCaps;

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
  const PlayerName& wbf,
  const string_view other)
{
  Matcher matcher(wbf, other);
  return matcher.run();
}
