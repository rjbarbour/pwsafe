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

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <limits.h>
#include <filesystem>
#include <string>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

extern char **environ;
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

namespace {

const char * const kChildEnv = "PWSAFE_TEST_AC9_CHILD";
const char * const kSaveFilter = "--gtest_filter=PWSprefsChild.save";
const char * const kReloadFilter = "--gtest_filter=PWSprefsChild.reload";

// Non-default values, so that saving writes both keys.
const bool kSavedUseLocal = true;
const unsigned int kSavedWordCount = 9;

#ifdef __APPLE__
stringT WithSlash(stringT dir)
{
  if (dir.empty() || dir[dir.size() - 1] != L'/')
    dir += L'/';
  return dir;
}
#endif

// True when the config directory and file are the ones the platform's path
// code chooses under HOME, checked before anything is written.
bool ConfigPathIsUnderHome()
{
  const stringT home = pws_os::getenv("HOME", true);
  if (home.empty() || !pws_os::getenv("PWS_PREFSDIR", true).empty())
    return false;
  if (PWSprefs::UserSetCfgFile())
    return false;

  const stringT dir = PWSdirs::GetConfigDir();
  // The directory must be inside HOME, not the executable directory fallback.
  if (dir.size() <= home.size() || dir.compare(0, home.size(), home) != 0 ||
      dir[home.size()] != '/')
    return false;
#ifdef __APPLE__
  // macOS: $HOME/.pwsafe/ (src/os/mac/dir.cpp)
  if (dir != WithSlash(home) + L".pwsafe/")
    return false;
#endif

  PWSprefs::GetInstance();
  PWSprefs::ConfigOption option;
  const stringT cfg = PWSprefs::GetConfigFile(option);
  return cfg == dir + PWSprefs::cfgFileName;
}

std::string ThisExecutable()
{
#ifdef __APPLE__
  char buf[PATH_MAX];
  uint32_t size = sizeof(buf);
  if (_NSGetExecutablePath(buf, &size) != 0)
    return std::string();
  char *resolved = realpath(buf, nullptr);
#else
  char *resolved = realpath("/proc/self/exe", nullptr);
#endif
  if (resolved == nullptr)
    return std::string();
  std::string path(resolved);
  free(resolved);
  return path;
}

// Starts this coretest again with HOME=home and the child flag set, runs
// only the named child test, and returns true iff it exits with 0.
bool RunChild(const std::string &exe, const std::string &home, const char *stage,
              const char *filter)
{
  std::vector<std::string> env;
  for (char **e = environ; *e != nullptr; ++e) {
    if (strncmp(*e, "HOME=", 5) == 0 || strncmp(*e, "PWS_PREFSDIR=", 13) == 0 ||
        strncmp(*e, "XDG_CONFIG_HOME=", 16) == 0 ||
        strncmp(*e, kChildEnv, strlen(kChildEnv)) == 0)
      continue;
    env.push_back(*e);
  }
  env.push_back("HOME=" + home);
  env.push_back(std::string(kChildEnv) + "=" + stage);

  std::vector<char *> envp;
  for (size_t i = 0; i < env.size(); ++i)
    envp.push_back(const_cast<char *>(env[i].c_str()));
  envp.push_back(nullptr);

  char *argv[] = {const_cast<char *>(exe.c_str()), const_cast<char *>(filter), nullptr};

  const pid_t pid = fork();
  if (pid < 0)
    return false;
  if (pid == 0) {
    execve(exe.c_str(), argv, &envp[0]);
    _exit(127);
  }
  int status = 0;
  while (waitpid(pid, &status, 0) < 0) {
    if (errno != EINTR)
      return false;
  }
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

// Finds the single pwsafe.cfg below dir, or returns an empty string.
std::string FindConfig(const std::filesystem::path &dir)
{
  std::string found;
  for (std::filesystem::recursive_directory_iterator it(dir), end; it != end; ++it) {
    if (it->is_regular_file() && it->path().filename() == "pwsafe.cfg") {
      if (!found.empty())
        return std::string();
      found = it->path().string();
    }
  }
  return found;
}

// True when an element named key is directly under a Preferences element.
bool HasPreferenceKey(const pugi::xml_node &node, const wchar_t *key)
{
  for (pugi::xml_node child = node.first_child(); child; child = child.next_sibling()) {
    if (wcscmp(child.name(), L"Preferences") == 0 && child.child(key))
      return true;
    if (HasPreferenceKey(child, key))
      return true;
  }
  return false;
}

} // namespace

TEST(PWSprefsChild, save)
{
  const char *stage = getenv(kChildEnv);
  if (stage == nullptr || strcmp(stage, "save") != 0)
    GTEST_SKIP() << "only runs as the child of passphrase_prefs_saved_under_home";

  ASSERT_TRUE(ConfigPathIsUnderHome());

  PWSprefs *prefs = PWSprefs::GetInstance();
  prefs->SetPref(PWSprefs::UseLocalPassphrasePolicy, kSavedUseLocal);
  prefs->SetPref(PWSprefs::PassphraseWordCount, kSavedWordCount);
  prefs->SaveApplicationPreferences();
}

TEST(PWSprefsChild, reload)
{
  const char *stage = getenv(kChildEnv);
  if (stage == nullptr || strcmp(stage, "reload") != 0)
    GTEST_SKIP() << "only runs as the child of passphrase_prefs_saved_under_home";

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

TEST(PWSprefsTest, passphrase_prefs_saved_under_home)
{
  if (getenv(kChildEnv) != nullptr)
    GTEST_SKIP() << "not run inside a child process";

  namespace fs = std::filesystem;
  const char *realHome = getenv("HOME");
  ASSERT_TRUE(realHome != nullptr && realHome[0] != '\0');

  std::string pattern = (fs::temp_directory_path() / "pwsafe-ac9-XXXXXX").string();
  std::vector<char> buf(pattern.begin(), pattern.end());
  buf.push_back('\0');
  ASSERT_TRUE(mkdtemp(&buf[0]) != nullptr);
  const std::string temp(&buf[0]);

  // Never let a child use the real HOME, and never touch the real prefs.
  char *realResolved = realpath(realHome, nullptr);
  char *tempResolved = realpath(temp.c_str(), nullptr);
  const bool separate = realResolved != nullptr && tempResolved != nullptr &&
                        strcmp(realResolved, tempResolved) != 0 && temp != realHome;
  free(realResolved);
  free(tempResolved);
  ASSERT_TRUE(separate);

  const std::string exe = ThisExecutable();
  ASSERT_FALSE(exe.empty());

  // A leftover file must not be able to make the test pass.
  const bool macCfgAbsent = !fs::exists(fs::path(temp) / ".pwsafe" / "pwsafe.cfg");
  const bool noCfgYet = FindConfig(temp).empty();
  EXPECT_TRUE(macCfgAbsent);
  EXPECT_TRUE(noCfgYet);

  const bool saved = RunChild(exe, temp, "save", kSaveFilter);
  EXPECT_TRUE(saved);

  const bool reloaded = saved && RunChild(exe, temp, "reload", kReloadFilter);
  EXPECT_TRUE(reloaded);

  const std::string cfg = FindConfig(temp);
  const bool cfgExists = !cfg.empty();
  EXPECT_TRUE(cfgExists);
  if (cfgExists) {
    pugi::xml_document doc;
    const bool loaded = doc.load_file(cfg.c_str());
    EXPECT_TRUE(loaded);
    const bool hasUseLocal = HasPreferenceKey(doc, L"UseLocalPassphrasePolicy");
    const bool hasWordCount = HasPreferenceKey(doc, L"PassphraseWordCount");
    EXPECT_TRUE(hasUseLocal);
    EXPECT_TRUE(hasWordCount);
  }

  fs::remove_all(temp);
}

#else // Windows

TEST(PWSprefsTest, passphrase_prefs_saved_under_home)
{
  GTEST_SKIP() << "HOME-based config location is only tested on macOS and Linux";
}

#endif
