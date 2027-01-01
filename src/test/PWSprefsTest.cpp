/*
* Copyright (c) 2026 Robert John Barbour.
* All rights reserved. Use of the code is allowed under the
* Artistic License 2.0 terms, as specified in the LICENSE file
* distributed with this code, or available from
* http://www.opensource.org/licenses/artistic-license-2.0.php
*/
// PWSprefsTest.cpp: Characterisation of passphrase-related application prefs

#ifdef WIN32
#include "../ui/Windows/stdafx.h"
#endif
#include "core/PWSprefs.h"
#include "core/Passphrase.h"
#include "gtest/gtest.h"

TEST(PWSprefsTest, passphrase_prefs_defaults_and_limits)
{
  const PWSprefs *prefs = PWSprefs::GetInstance();

  // Defaults come from the table, not from the tester's pwsafe.cfg
  EXPECT_FALSE(prefs->GetPrefDefVal(PWSprefs::UseLocalPassphrasePolicy));

  EXPECT_EQ(static_cast<unsigned int>(kDefaultPassphraseWords),
            prefs->GetPrefDefVal(PWSprefs::PassphraseWordCount));
  EXPECT_EQ(1, prefs->GetPrefMinVal(PWSprefs::PassphraseWordCount));
  EXPECT_EQ(99, prefs->GetPrefMaxVal(PWSprefs::PassphraseWordCount));
  EXPECT_EQ(kMinPassphraseWords, prefs->GetPrefMinVal(PWSprefs::PassphraseWordCount));
  EXPECT_EQ(kMaxPassphraseWords, prefs->GetPrefMaxVal(PWSprefs::PassphraseWordCount));
}

TEST(PWSprefsTest, passphrase_prefs_are_not_stored_in_the_safe)
{
  // Only database-scoped prefs go into the string saved in a safe's header,
  // so changing an application-scoped pref must leave that string unchanged.
  PWSprefs *prefs = PWSprefs::GetInstance();
  const bool appUseLocal = prefs->GetPref(PWSprefs::UseLocalPassphrasePolicy);
  prefs->SetupCopyPrefs();
  prefs->SetPref(PWSprefs::UseLocalPassphrasePolicy, false, true);
  prefs->SetPref(PWSprefs::PassphraseWordCount,
                 static_cast<unsigned int>(kDefaultPassphraseWords), true);
  const StringX before = prefs->Store(true);

  prefs->SetPref(PWSprefs::UseLocalPassphrasePolicy, true, true);
  prefs->SetPref(PWSprefs::PassphraseWordCount, 9u, true);
  EXPECT_TRUE(prefs->GetPref(PWSprefs::UseLocalPassphrasePolicy, true));
  EXPECT_EQ(9u, prefs->GetPref(PWSprefs::PassphraseWordCount, true));
  EXPECT_EQ(before, prefs->Store(true));

  // Changing the copy leaves the application value alone
  prefs->SetupCopyPrefs();
  EXPECT_EQ(appUseLocal, prefs->GetPref(PWSprefs::UseLocalPassphrasePolicy));
  EXPECT_EQ(appUseLocal, prefs->GetPref(PWSprefs::UseLocalPassphrasePolicy, true));
}

TEST(PWSprefsTest, existing_enum_positions_unchanged)
{
  // Indices must match upstream 3996b15; the new prefs are last so that
  // database prefs written by index stay compatible with older files.
  EXPECT_EQ(4, static_cast<int>(PWSprefs::UseDefaultUser));
  EXPECT_EQ(68, static_cast<int>(PWSprefs::VKShowTooltips));
  EXPECT_EQ(69, static_cast<int>(PWSprefs::UseLocalPassphrasePolicy));
  EXPECT_EQ(70, static_cast<int>(PWSprefs::NumBoolPrefs));

  EXPECT_EQ(0, static_cast<int>(PWSprefs::Column1Width));
  EXPECT_EQ(36, static_cast<int>(PWSprefs::DisplayMode));
  EXPECT_EQ(37, static_cast<int>(PWSprefs::PassphraseWordCount));
  EXPECT_EQ(38, static_cast<int>(PWSprefs::NumIntPrefs));
}

// AC 9: the passphrase application prefs are saved to, and reloaded from,
// the pwsafe.cfg that the platform's own path code picks under a fresh HOME.
// The prefs directory is cached on first use, so each step runs in a new
// coretest process started with HOME set to a temporary directory.
// Only macOS and Linux are covered; on Windows the tests are skipped.
#if defined(__APPLE__) || defined(__linux__)

#include "core/PWSdirs.h"
#include "core/pugixml/pugixml.hpp"
#include "os/env.h"

#include <array>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <dirent.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
extern char **environ;
#endif

namespace {

const char * const kChildEnv = "PWSAFE_TEST_AC9_CHILD";
const char * const kSaveFilter = "--gtest_filter=PWSprefsChild.save";
const char * const kReloadFilter = "--gtest_filter=PWSprefsChild.reload";
const int kExecFailed = 127;

// Non-default values, so that saving writes both keys.
const bool kSavedUseLocal = true;
const unsigned int kSavedWordCount = 9;

stringT WithSlash(stringT dir)
{
  if (dir.empty() || dir[dir.size() - 1] != L'/') {
    dir += L'/';
  }
  return dir;
}

bool StartsWith(const std::string &s, const char *prefix)
{
  return strncmp(s.c_str(), prefix, strlen(prefix)) == 0;
}

// True when the config directory and file are the ones the platform's path
// code chooses under HOME, checked before anything is written.
bool ConfigPathIsUnderHome()
{
  const stringT home = WithSlash(pws_os::getenv("HOME", false));
  if (home.size() <= 1 || !pws_os::getenv("PWS_PREFSDIR", false).empty()) {
    return false;
  }
  if (PWSprefs::UserSetCfgFile()) {
    return false;
  }

  // The directory must be inside HOME, not the executable directory fallback.
  const stringT dir = PWSdirs::GetConfigDir();
  if (dir.size() <= home.size() || dir.compare(0, home.size(), home) != 0) {
    return false;
  }
#ifdef __APPLE__
  // macOS: $HOME/.pwsafe/ (src/os/mac/dir.cpp)
  if (dir != home + L".pwsafe/") {
    return false;
  }
#endif

  PWSprefs::GetInstance();
  PWSprefs::ConfigOption option;
  const stringT cfg = PWSprefs::GetConfigFile(option);
  return cfg == dir + PWSprefs::cfgFileName;
}

std::string ThisExecutable()
{
#ifdef __APPLE__
  std::array<char, 4096> buf{};
  uint32_t size = buf.size();
  if (_NSGetExecutablePath(buf.data(), &size) != 0) {
    return {};
  }
  char *resolved = realpath(buf.data(), nullptr);
#else
  char *resolved = realpath("/proc/self/exe", nullptr);
#endif
  if (resolved == nullptr) {
    return {};
  }
  std::string path(resolved);
  free(resolved);
  return path;
}

// The environment for a child: this process's, with HOME replaced by home,
// PWS_PREFSDIR and XDG_CONFIG_HOME removed, and the child flag set.
std::vector<std::string> ChildEnvironment(const std::string &home, const char *stage)
{
  std::vector<std::string> env;
  for (char **e = environ; *e != nullptr; ++e) {
    const std::string entry(*e);
    if (StartsWith(entry, "HOME=") || StartsWith(entry, "PWS_PREFSDIR=") ||
        StartsWith(entry, "XDG_CONFIG_HOME=") || StartsWith(entry, kChildEnv)) {
      continue;
    }
    env.emplace_back(entry);
  }
  env.emplace_back("HOME=" + home);
  env.emplace_back(std::string(kChildEnv) + "=" + stage);
  return env;
}

// Starts this coretest again with HOME=home and the child flag set, runs
// only the named child test, and returns true iff it exits with 0.
bool RunChild(const std::string &exe, const std::string &home, const char *stage,
              const char *filter)
{
  std::vector<std::string> env = ChildEnvironment(home, stage);
  std::vector<char *> envp;
  for (std::string &entry : env) {
    envp.emplace_back(entry.data());
  }
  envp.emplace_back(nullptr);

  std::array<char *, 3> argv = {const_cast<char *>(exe.c_str()),
                                const_cast<char *>(filter), nullptr};

  const pid_t pid = fork();
  if (pid < 0) {
    return false;
  }
  if (pid == 0) {
    execve(exe.c_str(), argv.data(), envp.data());
    _exit(kExecFailed);
  }
  int status = 0;
  while (waitpid(pid, &status, 0) < 0) {
    if (errno != EINTR) {
      return false;
    }
  }
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

// Collects every pwsafe.cfg below dir. Symbolic links are not followed.
void FindConfigs(const std::string &dir, std::vector<std::string> &found)
{
  DIR *d = opendir(dir.c_str());
  if (d == nullptr) {
    return;
  }
  for (const dirent *ent = readdir(d); ent != nullptr; ent = readdir(d)) {
    const std::string name(ent->d_name);
    if (name == "." || name == "..") {
      continue;
    }
    const std::string path = dir + "/" + name;
    struct stat st {};
    if (lstat(path.c_str(), &st) != 0) {
      continue;
    }
    if (S_ISDIR(st.st_mode)) {
      FindConfigs(path, found);
    } else if (S_ISREG(st.st_mode) && name == "pwsafe.cfg") {
      found.emplace_back(path);
    }
  }
  closedir(d);
}

// The single pwsafe.cfg below dir, or an empty string.
std::string FindConfig(const std::string &dir)
{
  std::vector<std::string> found;
  FindConfigs(dir, found);
  return found.size() == 1 ? found[0] : std::string();
}

void RemoveTree(const std::string &path)
{
  struct stat st {};
  if (lstat(path.c_str(), &st) != 0) {
    return;
  }
  if (!S_ISDIR(st.st_mode)) {
    unlink(path.c_str());
    return;
  }
  DIR *d = opendir(path.c_str());
  if (d != nullptr) {
    for (const dirent *ent = readdir(d); ent != nullptr; ent = readdir(d)) {
      const std::string name(ent->d_name);
      if (name != "." && name != "..") {
        RemoveTree(path + "/" + name);
      }
    }
    closedir(d);
  }
  rmdir(path.c_str());
}

bool Exists(const std::string &path)
{
  struct stat st {};
  return lstat(path.c_str(), &st) == 0;
}

// A new empty temporary directory, or an empty string.
std::string MakeTempDir()
{
  const char *base = getenv("TMPDIR");
  std::string pattern = (base != nullptr && base[0] != '\0') ? base : "/tmp";
  if (pattern[pattern.size() - 1] != '/') {
    pattern += '/';
  }
  pattern += "pwsafe-ac9-XXXXXX";
  std::vector<char> buf(pattern.begin(), pattern.end());
  buf.emplace_back('\0');
  return mkdtemp(buf.data()) != nullptr ? std::string(buf.data()) : std::string();
}

// True when dir is not the real HOME, so a child can never use the real one.
bool IsDifferentFromRealHome(const std::string &dir)
{
  const char *realHome = getenv("HOME");
  if (realHome == nullptr || realHome[0] == '\0' || dir == realHome) {
    return false;
  }
  char *realResolved = realpath(realHome, nullptr);
  char *dirResolved = realpath(dir.c_str(), nullptr);
  const bool different = realResolved != nullptr && dirResolved != nullptr &&
                         strcmp(realResolved, dirResolved) != 0;
  free(realResolved);
  free(dirResolved);
  return different;
}

// True when an element named key is directly under a Preferences element.
bool HasPreferenceKey(const pugi::xml_node &node, const wchar_t *key)
{
  for (pugi::xml_node child = node.first_child(); child != nullptr;
       child = child.next_sibling()) {
    if (wcscmp(child.name(), L"Preferences") == 0 && child.child(key) != nullptr) {
      return true;
    }
    if (HasPreferenceKey(child, key)) {
      return true;
    }
  }
  return false;
}

// True when the single pwsafe.cfg below temp exists, parses, and has both
// key names under Preferences.
bool SavedConfigHasBothKeys(const std::string &temp)
{
  const std::string cfg = FindConfig(temp);
  pugi::xml_document doc;
  if (cfg.empty() || !doc.load_file(cfg.c_str())) {
    return false;
  }
  return HasPreferenceKey(doc, L"UseLocalPassphrasePolicy") &&
         HasPreferenceKey(doc, L"PassphraseWordCount");
}

} // namespace

TEST(PWSprefsChild, save)
{
  const char *stage = getenv(kChildEnv);
  if (stage == nullptr || strcmp(stage, "save") != 0) {
    GTEST_SKIP() << "only runs as the child of passphrase_prefs_saved_under_home";
  }

  ASSERT_TRUE(ConfigPathIsUnderHome());

  PWSprefs *prefs = PWSprefs::GetInstance();
  prefs->SetPref(PWSprefs::UseLocalPassphrasePolicy, kSavedUseLocal);
  prefs->SetPref(PWSprefs::PassphraseWordCount, kSavedWordCount);
  prefs->SaveApplicationPreferences();
}

TEST(PWSprefsChild, reload)
{
  const char *stage = getenv(kChildEnv);
  if (stage == nullptr || strcmp(stage, "reload") != 0) {
    GTEST_SKIP() << "only runs as the child of passphrase_prefs_saved_under_home";
  }

  ASSERT_TRUE(ConfigPathIsUnderHome());

  const PWSprefs *prefs = PWSprefs::GetInstance();
  // Booleans only, so a failure does not print the stored values.
  const bool useLocalReloaded =
    prefs->GetPref(PWSprefs::UseLocalPassphrasePolicy) == kSavedUseLocal;
  const bool wordCountReloaded =
    prefs->GetPref(PWSprefs::PassphraseWordCount) == kSavedWordCount;
  EXPECT_TRUE(useLocalReloaded);
  EXPECT_TRUE(wordCountReloaded);
}

// Runs both children in temp and checks the cfg file they leave behind.
bool SaveAndReloadInTempHome(const std::string &temp)
{
  const std::string exe = ThisExecutable();
  if (exe.empty()) {
    return false;
  }
  // A leftover file must not be able to make the test pass.
  if (Exists(temp + "/.pwsafe/pwsafe.cfg") || !FindConfig(temp).empty()) {
    return false;
  }
  if (!RunChild(exe, temp, "save", kSaveFilter)) {
    return false;
  }
  if (!RunChild(exe, temp, "reload", kReloadFilter)) {
    return false;
  }
  return SavedConfigHasBothKeys(temp);
}

TEST(PWSprefsTest, passphrase_prefs_saved_under_home)
{
  if (getenv(kChildEnv) != nullptr) {
    GTEST_SKIP() << "not run inside a child process";
  }

  const std::string temp = MakeTempDir();
  ASSERT_FALSE(temp.empty());

  // Never let a child use the real HOME, and never touch the real prefs.
  const bool separate = IsDifferentFromRealHome(temp);
  const bool passed = separate && SaveAndReloadInTempHome(temp);
  EXPECT_TRUE(separate);
  EXPECT_TRUE(passed);

  RemoveTree(temp);
}

#else // Windows

TEST(PWSprefsTest, passphrase_prefs_saved_under_home)
{
  GTEST_SKIP() << "HOME-based config location is only tested on macOS and Linux";
}

#endif
