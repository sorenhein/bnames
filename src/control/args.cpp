/* 
   Part of Bnames.

   Copyright (C) 2026 by Soren Hein.

   See LICENSE and README.
*/

// These functions parse the command line for options.


#include <iostream>
#include <climits>
#include <cerrno>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <functional>
#include <unordered_map>
#include <string>

#include "args.h"
#include "../util/utils.h"

using namespace std;

namespace fs = std::filesystem;


struct OptEntry
{
  string shortName;
  string longName;
  unsigned numArgs;
};

#define BRIDGE_NUM_OPTIONS 9

static const OptEntry OPT_LIST[BRIDGE_NUM_OPTIONS] =
{
  {"i", "infile", 1},
  {"I", "indir", 1},
  {"e", "wbffile", 1},
  {"E", "wbfnew", 1},
  {"C", "countrydir", 1},
  {"c", "country", 1},
  {"w", "write", 0},
  {"s", "stats", 0},
  {"v", "verbose", 1}
};

static string shortOptsAll, shortOptsWithArg;

static int getNextArgToken(
  int argc,
  char * argv[]);

static void setDefaults(Options& options);

static void printFileOption(
  const FileOption& fopt,
  const string& text);

static void checkArgs(const Options& options);


void usage(
  const char base[])
{
  string basename(base);
  const size_t l = basename.find_last_of("\\/");
  if (l != string::npos)
    basename.erase(0, l+1);

  cout <<

    "Usage: " << basename << " [options]\n\n" <<
    "-i, --infile s     Input file.\n" <<
    "\n" <<
    "-I, --indir s      Input directory.  Read files recursively.\n" <<
    "\n" <<
    "-e, --wbffile e    The WBF player file. (Default: internal path)\n" <<
    "\n" <<
    "-E, --wbfnew e     New WBF players to be merged, read after the\n" <<
    "                   WBF file.  Only they are matched to the\n" <<
    "                   national lists, into <stem>_match.txt etc.\n" <<
    "                   (Default: not set)\n" <<
    "\n" <<
    "-C, --countrydir s Directory of countries.  (Default: internal path).\n" <<
    "\n" <<
    "-c, --country s    Only these national lists, comma-separated\n" <<
    "                   (e.g. bulgaria,poland).  (Default: all)\n" <<
    "\n" <<
    "-w, --write        Set if rewriting names.txt files. (Default: not)\n" <<
    "\n" <<
    "-s, --stats        Output length stats of free-form fields.\n" <<
    "                   (Default: not set)\n" <<
    "\n" <<
    "-v, -verbose n     Verbosity (default: 0x0).  Bits:\n" <<
    "                   0x01: Undefined.\n" <<
    "                   0x02: Undefined.\n" <<
    "                   0x04: Undefined.\n" <<
    endl;
}


static int nextToken = 1;
static char * optarg;

static int getNextArgToken(
  int argc,
  char * argv[])
{
  // 0 means done, -1 means error.

  if (nextToken >= argc)
    return 0;

  string str(argv[nextToken]);
  if (str[0] != '-' || str.size() == 1)
    return -1;

  if (str[1] == '-')
  {
    if (str.size() == 2)
      return -1;
    str.erase(0, 2);
  }
  else if (str.size() == 2)
    str.erase(0, 1);
  else
    return -1;

  for (unsigned i = 0; i < BRIDGE_NUM_OPTIONS; i++)
  {
    if (str == OPT_LIST[i].shortName || str == OPT_LIST[i].longName)
    {
      if (OPT_LIST[i].numArgs == 1)
      {
        if (nextToken+1 >= argc)
          return -1;

        optarg = argv[nextToken+1];
        nextToken += 2;
      }
      else
        nextToken++;

      return str[0];
    }
  }

  return -1;
}


static bool readParameters(
  const fs::path& file, 
  Options& options)
{
  ifstream in(file);
  if (! in)
  {
    cerr << "Cannot open " << toUtf8(file) << "\n";
    return false;
  }

  const unordered_map<string, function<void(const string&)>> setters =
  {
    {"DIR_INPUT",
      [&options](const string& v) { options.dirInput = {true, v}; }},
    {"DIR_COUNTRY",
      [&options](const string& v) { options.dirCountry = {true, v}; }},
    {"FILE_WBF",
      [&options](const string& v) { options.fileWBF = {true, v}; }},
    {"FILE_RESULTS",
      [&options](const string& v) { options.fileResults = {true, v}; }},
    {"FILE_SKIPS",
      [&options](const string& v) { options.fileSkips = {true, v}; }},
    {"BBO_NAMES",
      [&options](const string& v) { options.fileBBONames = {true, v}; }},
    {"THREE_LETTER_CODES",
      [&options](const string& v) { options.fileTLC = {true, v}; }},
    {"FILE_ORGANIZATIONS",
      [&options](const string& v) { options.fileOrganizations = {true, v}; }},
    {"DIR_RESULTS",
      [&options](const string& v) { options.dirResults = {true, v}; }},
    {"FILE_ALL_NAMES",
      [&options](const string& v) { options.fileAllNames = {true, v}; }},
    {"FILE_NAME_CHECK",
      [&options](const string& v) { options.fileNameCheck = {true, v}; }},
    {"FILE_NEW_PLAYERS",
      [&options](const string& v) { options.fileNewPlayers = {true, v}; }},
    {"FILE_NEW_TEAMS",
      [&options](const string& v) { options.fileNewTeams = {true, v}; }},
    {"FILE_NAME_SEARCH",
      [&options](const string& v) { options.fileNameSearch = {true, v}; }},
    {"DIR_RANKINGS",
      [&options](const string& v) { options.dirRankings = {true, v}; }},
    {"TOURNAMENT_GREP",
      [&options](const string& v) { options.tournamentGrep = {true, v}; }},
  };

  string line, key;
  unsigned lineNo = 0;

  while (getline(in, line))
  {
    lineNo++;
    line = trimmed(line);
    if (line.empty() || line.front() == '#')
      continue;

    // A keyword is waiting, but this line isn't a quoted value.
    if (! key.empty() && line.front() != '"')
    {
      cerr << "Line " << lineNo << ": no value for " << key << "\n";
      key.clear();
    }

    if (key.empty())
    {
      key = line;
      continue;
    }

    const auto it = setters.find(key);
    if (it == setters.end())
      cerr << "Line " << lineNo << ": unknown parameter " << key << "\n";
    else
      it->second(unquote(line));

    key.clear();
  }

  if (! key.empty())
    cerr << "No value for " << key << " at end of file\n";

  return true;
}


static void setDefaults(Options& options)
{
  options.fileInput = {false, ""};
  options.dirInput = {false, ""};
  options.dirCountry = {false, ""};
  options.nationals = {false, ""};
  options.fileWBF = {false, ""};
  options.fileWBFNew = {false, ""};
  options.fileResults = {false, ""};
  options.fileSkips = {false, ""};
  options.fileBBONames = {false, ""};
  options.fileTLC = {false, ""};
  options.fileOrganizations = {false, ""};
  options.dirResults = {false, ""};
  options.fileAllNames = {false, ""};
  options.fileNameCheck = {false, ""};
  options.fileNewPlayers = {false, ""};
  options.fileNewTeams = {false, ""};
  options.fileNameSearch = {false, ""};
  options.dirRankings = {false, ""};
  options.tournamentGrep = {false, ""};

  options.writeFlag = false;
  options.statsFlag = false;

  options.verbose1 = false;
  options.verbose2 = true;
  options.verbose3 = false;

  readParameters("resources/parameters.txt", options);
}


static void printFileOption(
  const FileOption& fopt,
  const string& text)
{
  cout << setw(12) << text;
  if (fopt.setFlag)
    cout << setw(12) << fopt.name << "\n";
  else
    cout << setw(12) << "(not set)" << "\n";
}


void printOptions(const Options& options)
{
  cout << left;
  printFileOption(options.fileInput, "infile");
  printFileOption(options.dirInput, "indir");

  printFileOption(options.fileWBF, "wbffile");
  printFileOption(options.fileWBFNew, "wbfnew");
  printFileOption(options.dirCountry, "countrydir");
  printFileOption(options.nationals, "country");

  if (options.writeFlag)
    cout << setw(12) << "write" << setw(12) << "set" << "\n";
  else
    cout << setw(12) << "write" << setw(12) << "not set" << "\n";

  if (options.statsFlag)
    cout << setw(12) << "stats" << setw(12) << "set" << "\n";
  else
    cout << setw(12) << "stats" << setw(12) << "not set" << "\n";

  if (options.verbose1)
    cout << setw(12) << "verbose1" << setw(12) << "set" << "\n";
  else
    cout << setw(12) << "verbose1" << setw(12) << "not set" << "\n";

  if (options.verbose2)
    cout << setw(12) << "verbose2" << setw(12) << "set" << "\n";
  else
    cout << setw(12) << "verbose2" << setw(12) << "not set" << "\n";

  if (options.verbose3)
    cout << setw(12) << "verbose3" << setw(12) << "set" << "\n";
  else
    cout << setw(12) << "verbose3" << setw(12) << "not set" << "\n";
}


static void checkArgs(const Options& options)
{
  if (options.fileInput.setFlag && options.dirInput.setFlag)
  {
    cout << "Cannot use both -i and -I." << endl;
    exit(0);
  }

  if (! options.fileInput.setFlag && ! options.dirInput.setFlag)
  {
    cout << "Must use one of -i and -I." << endl;
    exit(0);
  }
}


void readArgs(
  int argc,
  char * argv[],
  Options& options)
{
  for (unsigned i = 0; i < BRIDGE_NUM_OPTIONS; i++)
  {
    shortOptsAll += OPT_LIST[i].shortName;
    if (OPT_LIST[i].numArgs)
      shortOptsWithArg += OPT_LIST[i].shortName;
  }

  if (argc == 1)
  {
    usage(argv[0]);
    exit(0);
  }

  setDefaults(options);

  int c;
  long m;
  bool errFlag = false;
  string stmp;
  char * temp;

  while ((c = getNextArgToken(argc, argv)) > 0)
  {
    switch(c)
    {
      case 'i':
        options.fileInput = {true, optarg};
        break;

      case 'I':
        options.dirInput = {true, optarg};
        break;

      case 'e':
        options.fileWBF = {true, optarg};
        break;

      case 'E':
        options.fileWBFNew = {true, optarg};
        break;

      case 'C':
        options.dirCountry = {true, optarg};
        break;

      case 'c':
        options.nationals = {true, optarg};
        break;

      case 'w':
        options.writeFlag = true;
        break;

      case 's':
        options.statsFlag = true;
        break;

      case 'v':
        errno = 0;
        m = strtol(optarg, &temp, 0);
        if (temp == optarg || temp == nullptr ||
            ((m == LONG_MIN || m == LONG_MAX) && errno == ERANGE))
        {
          cout << "Could not parse verbose\n";
          nextToken -= 2;
          errFlag = true;
        }
        
        options.verbose1 = ((m & 0x01) != 0);
        options.verbose2 = ((m & 0x02) != 0);
        options.verbose3 = ((m & 0x04) != 0);
        break;

      default:
        cout << "Unknown option\n";
        errFlag = true;
        break;
    }
    if (errFlag)
      break;
  }

  if (errFlag || c == -1)
  {
    cout << "Error while parsing option '" << argv[nextToken] << "'\n";
    cout << "Invoke the program without arguments for help" << endl;
    exit(0);
  }

  checkArgs(options);
}

