/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/


#include <algorithm>
#include <filesystem>
#include <functional>
#include <iostream>
#include <unordered_set>

#include "control/args.h"
#include "files/NameFiles.h"
#include "files/CountryFiles.h"
#include "national/NationalDB.h"
#include "playerdb/PlayerDB.h"
#include "tournamentdb/TournamentDB.h"
#include "results/ResultsDB.h"
#include "match/NameCheck.h"
#include "match/NationalMatch.h"
#include "match/NewPlayers.h"
#include "match/PlayerIndex.h"
#include "match/RankingMatch.h"
#include "match/SearchCheck.h"
#include "match/WBFDuplicates.h"
#include "tags/TagCodes.h"
#include "stats/Timer.h"
#include "util/utils.h"


using namespace std;


namespace
{
  // Runs f and returns its elapsed time, e.g. "0.081 seconds".
  string timed(const function<void()>& f)
  {
    Timer timer;
    timer.start();
    f();
    timer.stop();
    return timer.str(3);
  }


  // Three-letter country codes, with the directory under dirCountry
  // (may be empty), the display name as in the WBF file and the
  // prefix of NBO numbers (may be empty), nationalities such as Dutch
  // and other names, both separated by '|' (may be empty), and the
  // federation: the code of the country whose federation keeps the
  // members and their points (USA for Bermuda, in the ACBL), which
  // may be left out.
  void readCountries(
    const Options& options,
    CountryFiles& filesCountries,
    TagCodes& countries)
  {
    if (options.fileTLC.setFlag)
      countries.load(options.fileTLC.name, ",",
        {"dir", "display", "wbf", "nationality", "aliases",
          "federation"},
        {"nationality", "aliases"}, {"federation"}, 1);
    cout << "Read " << countries.size() << " country codes\n";

    // A federation is another known country, which has none itself.
    for (const auto& code: countries.codes())
    {
      const string fed = countries.lookup(code, "federation");
      if (fed.empty())
        continue;
      if (! countries.hasCode(fed) || upperAscii(fed) == code)
        cout << "Country " << code << ": bad federation " << fed <<
          "\n";
      else if (! countries.lookup(fed, "federation").empty())
        cout << "Country " << code << ": federation " << fed <<
          " has a federation itself\n";
    }

    CountryTask ctask;
    while (filesCountries.next(ctask))
    {
      if (countries.code("dir", toUtf8(ctask.dirCountry)).empty())
        cout << "No country code for directory " <<
          toUtf8(ctask.dirCountry) << "\n";
    }
    filesCountries.rewind();
  }


  // The WBF player file, the tournaments with their BBO files, and the
  // scraped results (from FILE_ALL_NAMES unless DIR_RESULTS has
  // changed).
  void readInputs(
    const Options& options,
    const TagCodes& countries,
    PlayerDB& playerDB,
    TournamentDB& tournamentDB,
    ResultsDB& resultsDB)
  {
    string t = timed([&]
    {
      if (! playerDB.readWBF(options, countries))
        cout << "Errors reading the WBF file\n";
    });
    cout << "Read " << playerDB.size() << " WBF players in " << t << "\n";

    // Flagged, to deprecate one or the other by hand.
    vector<const Player *> severalNBO;
    for (const auto& [wbf, player]: playerDB.list())
      if (player.nboAll().size() > 1)
        severalNBO.push_back(&player);
    sort(severalNBO.begin(), severalNBO.end(),
      [](const Player * a, const Player * b) { return a->wbf() < b->wbf(); });
    if (! severalNBO.empty())
      cout << severalNBO.size() << " WBF players with several NBO numbers:\n";
    for (const auto * p: severalNBO)
    {
      cout << "  WBF " << p->wbf() << " " << p->name().str() << ":";
      for (const auto& w: p->nboAll())
        cout << " " << w.str();
      cout << "\n";
    }

    // ORGANIZATION codes for the tournaments.
    TagCodes organizations;
    if (options.fileOrganizations.setFlag)
      organizations.load(options.fileOrganizations.name, ",", {"name"});

    t = timed([&]
    {
      if (! tournamentDB.readResults(options, {countries, organizations}))
        cout << "Errors reading the tournament file\n";
    });
    cout << "Read " << tournamentDB.size() << " tournaments with " <<
      tournamentDB.sizeBBO() << " BBO files in " << t << "\n";

    t = timed([&]
    {
      if (! resultsDB.read(options, countries))
        cout << "Errors reading the scraped results\n";
    });
    cout << "Read " << resultsDB.size() << " result nodes with " <<
      resultsDB.sizeNames() << " names from " <<
      (resultsDB.readFromTree() ? "the result directories" :
        "the all-names file") << " in " << t << "\n";
  }


  void cannotWrite(const string& fname)
  {
    cout << "Cannot write " << fname << "\n";
  }


  // The result names with WBF numbers: checked against the WBF file,
  // searched without the numbers, and the numbers that are not in the
  // WBF file listed as blocks for it.
  void matchResults(
    const Options& options,
    const TagCodes& countries,
    const PlayerDB& playerDB,
    const PlayerIndex& playerIndex,
    const ResultsDB& resultsDB)
  {
    NameCheck nameCheck;
    string t = timed([&] { nameCheck.run(resultsDB, playerDB); });
    cout << "Checked the result names against their WBF numbers in " <<
      t << ":\n" << nameCheck.summary();
    if (options.fileNameCheck.setFlag &&
        ! nameCheck.write(options.fileNameCheck.name))
      cannotWrite(options.fileNameCheck.name);

    SearchCheck searchCheck;
    t = timed([&]
    {
      searchCheck.run(resultsDB, playerDB, playerIndex, countries);
    });
    cout << "Searched the result names without their WBF numbers in " <<
      t << ":\n" << searchCheck.summary();
    if (options.fileNameSearch.setFlag &&
        ! searchCheck.write(options.fileNameSearch.name, playerIndex))
      cannotWrite(options.fileNameSearch.name);

    NewPlayers newPlayers;
    newPlayers.run(resultsDB, playerDB, countries);
    cout << newPlayers.summary();
    if (options.fileNewPlayers.setFlag &&
        ! newPlayers.writePlayers(options.fileNewPlayers.name))
      cannotWrite(options.fileNewPlayers.name);
    if (options.fileNewTeams.setFlag &&
        ! newPlayers.writeTeams(options.fileNewTeams.name))
      cannotWrite(options.fileNewTeams.name);
  }


  // The WBF rankings, each name searched in the WBF file.
  void matchRankings(
    const Options& options,
    const TagCodes& countries,
    const PlayerDB& playerDB,
    const PlayerIndex& playerIndex)
  {
    if (! options.dirRankings.setFlag)
      return;

    RankingMatch rankingMatch;
    bool ok = true;
    const string t = timed([&]
    {
      ok = rankingMatch.run(options.dirRankings.name, countries,
        playerDB, playerIndex);
    });
    cout << "Matched the WBF rankings to the WBF file in " << t <<
      (ok ? "" : " (with errors)") << "\n";

    // Files without the WBF field get it; files with it (edited by
    // hand) are only checked.
    if (rankingMatch.matching())
    {
      cout << rankingMatch.summary();
      const string fname = options.dirRankings.name + "/wbf_match.txt";
      if (! rankingMatch.write(fname, playerIndex))
        cannotWrite(fname);
    }
    if (rankingMatch.checking())
    {
      cout << "Checked the WBF numbers of the rankings:\n" <<
        rankingMatch.checkSummary();
      const string fname = options.dirRankings.name + "/wbf_check.txt";
      if (! rankingMatch.writeCheck(fname, playerIndex))
        cannotWrite(fname);
    }
  }


  // The national player lists, one country at a time as each one's
  // format is settled.
  const unordered_set<string> NATIONAL_DIRS =
  {
    "albania", "armenia", "aruba", "australia", "austria",
    "bangladesh", "barbados", "belarus", "belgium", "bulgaria",
    "costa_rica", "cyprus", "czech_republic", "egypt", "estonia",
    "finland", "georgia", "germany", "greece", "guadeloupe",
    "iceland", "india", "jamaica", "jordan", "kenya", "kuwait",
    "lebanon", "malaysia", "malta", "martinique", "mauritius",
    "morocco", "new_zealand", "pakistan", "poland", "reunion",
    "romania", "saint_lucia", "slovakia", "slovenia", "south_africa",
    "sri_lanka", "switzerland", "syria", "trinidad_and_tobago",
    "tunisia", "turkey", "uganda", "ukraine", "united_arab_emirates",
    "zambia", "zimbabwe"
  };

  // The match files are named after the WBF file: wbf_match.txt and
  // wbf_reverse.txt for wbf.txt, wbf2_match.txt for wbf2.txt.  The
  // irregularities do not depend on it and are written only for the
  // main file.
  // With -c, only the national lists named there (comma-separated),
  // each of which must be in NATIONAL_DIRS; else all of them.
  bool nationalDirs(
    const Options& options,
    unordered_set<string>& dirs)
  {
    if (! options.nationals.setFlag)
    {
      dirs = NATIONAL_DIRS;
      return true;
    }

    vector<string> parts;
    splitTrimmed(options.nationals.name, ",", parts);
    bool ok = true;
    for (const auto& dir: parts)
    {
      if (NATIONAL_DIRS.count(dir))
        dirs.insert(dir);
      else
      {
        cerr << "-c: '" << dir << "' is not a national list\n";
        ok = false;
      }
    }
    return ok;
  }

  void readNationalLists(
    const unordered_set<string>& dirs,
    CountryFiles& filesCountries,
    const TagCodes& countries,
    const PlayerDB& playerDB,
    const PlayerIndex& playerIndex,
    const string& stem)
  {
    const bool mainFile = (stem == "wbf");
    CountryTask cfiles;
    while (filesCountries.next(cfiles))
    {
      const string dir = toUtf8(cfiles.dirCountry);
      if (! dirs.count(dir))
        continue;

      NationalDB nationalDB;
      const string t = timed([&]
      {
        nationalDB.read(cfiles, countries.code("dir", dir));
      });
      cout << "Read a national list in " << t << ", " <<
        nationalDB.errorCount() << " errors\n";
      cout << nationalDB.summary();

      if (mainFile)
      {
        const string irrFile = toUtf8(cfiles.filePlayers.parent_path() /
          "irregular.txt");
        if (! nationalDB.writeIrregular(irrFile))
          cannotWrite(irrFile);
        else
          cout << "  " << nationalDB.irregularCount() <<
            " irregularities in " << irrFile << "\n";
      }

      // The WBF players of the country, matched to the list.
      NationalMatch nationalMatch;
      const string code = countries.code("dir", dir);
      const string tm = timed([&]
      {
        nationalMatch.run(playerDB, nationalDB, code);
      });
      cout << "Matched the WBF players of " << code << " to the list in " <<
        tm << ":\n" << nationalMatch.summary();
      const string matchFile = toUtf8(cfiles.filePlayers.parent_path() /
        (stem + "_match.txt"));
      if (! nationalMatch.write(matchFile))
        cannotWrite(matchFile);

      // The other way: the list's players in the WBF file.
      const string tr = timed([&] { nationalMatch.runReverse(playerIndex); });
      cout << "Searched the list of " << code << " in the WBF file in " <<
        tr << ":\n" << nationalMatch.reverseSummary();
      const string reverseFile = toUtf8(cfiles.filePlayers.parent_path() /
        (stem + "_reverse.txt"));
      if (! nationalMatch.writeReverse(reverseFile))
        cannotWrite(reverseFile);
    }
  }
}


int main(int argc, char * argv[])
{
  Options options;
  readArgs(argc, argv, options);

  unordered_set<string> dirs;
  if (! nationalDirs(options, dirs))
    return 1;

  Timer timer;
  timer.start();

  // The names files and the country directories.
  NameFiles filesNames;
  filesNames.set(options);
  cout << "Made a names list of " << filesNames.size() << "\n";

  // TODO There may also be a supplement.txt file.
  CountryFiles filesCountries;
  filesCountries.set(options);
  cout << "Made a countries list of " << filesCountries.size() << "\n";

  TagCodes countries;
  readCountries(options, filesCountries, countries);

  PlayerDB playerDB;
  TournamentDB tournamentDB;
  ResultsDB resultsDB;
  readInputs(options, countries, playerDB, tournamentDB, resultsDB);

  // The players indexed by name parts and country, for finding names
  // without their WBF numbers.
  PlayerIndex playerIndex;
  const string t = timed([&] { playerIndex.build(playerDB); });
  cout << "Indexed " << playerIndex.size() << " players in " << t <<
    ":\n" << playerIndex.summary();

  // The files made from the WBF file are named after it, or after the
  // file of new players if there is one (wbf2.txt: wbf2_match.txt).
  const std::filesystem::path wbfPath(options.fileWBFNew.setFlag ?
    options.fileWBFNew.name : options.fileWBF.name);
  const string stem = toUtf8(wbfPath.stem());

  WBFDuplicates duplicates;
  duplicates.run(playerDB);
  const string dupFile = toUtf8(wbfPath.parent_path() /
    (stem + "_duplicates.txt"));
  cout << "Checked the WBF players for shared NBO numbers and names:\n" <<
    duplicates.summary();
  if (! duplicates.write(dupFile))
    cannotWrite(dupFile);

  // Another WBF file than wbf.txt, or new players to be merged, are
  // only matched to the national lists, so that the files made from
  // wbf.txt stay as they are.
  if (stem == "wbf")
  {
    matchResults(options, countries, playerDB, playerIndex, resultsDB);
    matchRankings(options, countries, playerDB, playerIndex);
  }
  else
    cout << "WBF file " << stem << ": only the national lists, into " <<
      stem << "_match.txt and " << stem << "_reverse.txt\n";

  readNationalLists(dirs, filesCountries, countries, playerDB,
    playerIndex, stem);

  timer.stop();
  cout << "Time spent overall (elapsed): " << timer.str(2) << "\n";
}
