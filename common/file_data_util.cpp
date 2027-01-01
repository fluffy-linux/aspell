#include <glob.h>

#include "config.hpp"
#include "file_util.hpp"
#include "file_data_util.hpp"
#include "string_list.hpp"

// With GLOB_PATHS (Fluffy's glibc) the matches come from its index.
#ifndef GLOB_PATHS
#  define GLOB_PATHS 0
#endif

namespace acommon {
  
  // The directories of word-list-path.  One of them can have `*' for a
  // component: then it is every directory that it matches, so that each
  // language's word lists and data files can be in a package of their own.
  void get_word_list_dirs(const Config * config, StringList & dirs)
  {
    StringList path;
    config->retrieve_list("word-list-path", &path);
    StringListEnumeration els = path.elements_obj();
    const char * dir;
    while ( (dir = els.next()) != 0) {
      glob_t found;
      if (glob(dir, GLOB_PATHS, 0, &found) != 0) continue;
      for (size_t i = 0; i != found.gl_pathc; ++i)
        dirs.add(found.gl_pathv[i]);
      globfree(&found);
    }
  }

  // Whether DIR, which ends in `/', has LANG's data file, or, as
  // find_language() goes on to, that of the language without its country.
  static bool has_language(const String & dir, String lang)
  {
    for (;;) {
      String file = dir; file += lang; file += ".dat";
      if (file_exists(file)) return true;
      size_t pos = lang.size();
      while (pos > 0 && lang[pos - 1] != '-' && lang[pos - 1] != '_') --pos;
      if (pos == 0) return false;
      lang.resize(pos - 1);
    }
  }

  // Fill in values for a local data directory and a system data directory
  // The values are stored under the keys local-data-dir and data-dir.
  // If the is no local-data-dir value, use the directory from master-path.
  // If there is no directory in master-path, use the current working dir.
  // FIXME: The case when there is no "/" in the master-path should not
  //   happen since it is an internal option.  Unofficially, it can still
  //   be set by the user.  This needs to eventually be fixed.
  // If neither has the language's data file, but a directory of
  //   word-list-path has, that is the local one.
  void fill_data_dir(const Config * config, String & dir1, String & dir2) {
    if (config->have("local-data-dir")) {
      dir1 = config->retrieve("local-data-dir");
      if (!dir1.empty() && dir1[dir1.size()-1] != '/') dir1 += '/';
    } else {
      dir1 = config->retrieve("master-path");
      size_t pos = dir1.rfind('/');
      if (pos != String::npos)
        dir1.resize(pos + 1);
      else
        dir1 = "./";
    }
    dir2 = config->retrieve("data-dir");
    if (dir2[dir2.size()-1] != '/') dir2 += '/';

    String lang = config->retrieve("lang");
    if (has_language(dir1, lang) || has_language(dir2, lang)) return;
    StringList dirs;
    get_word_list_dirs(config, dirs);
    StringListEnumeration els = dirs.elements_obj();
    const char * dir;
    while ( (dir = els.next()) != 0) {
      String dir0 = dir;
      if (dir0[dir0.size()-1] != '/') dir0 += '/';
      if (has_language(dir0, lang)) {
        dir1 = dir0;
        return;
      }
    }
  }
  
  const String & find_file(String & file,
                           const String & dir1, const String & dir2, 
                           const String & name, const char * extension)
  {
    file = dir1 + name + extension;
    if (file_exists(file)) return dir1;
    file = dir2 + name + extension;
    return dir2;
  }

  bool find_file(String & file,
                 const String & dir1, const String & dir2, 
                 const String & name, 
                 ParmString preext, ParmString ext)
  {
    bool try_name_only = false;
    if (name.size() > ext.size() 
        && memcmp(name.c_str() + name.size() - ext.size(), 
                  ext, ext.size()) == 0) try_name_only = true;
    if (!try_name_only) {
      String n = name; n += preext; n += ext;
      file = dir1 + n;
      if (file_exists(file)) return true;
      file = dir2 + n;
      if (file_exists(file)) return true;

      n = name; n += ext;
      file = dir1 + n;
      if (file_exists(file)) return true;
      file = dir2 + n;
      if (file_exists(file)) return true;
    }

    file = dir1 + name;
    if (file_exists(file)) return true;
    file = dir2 + name;
    if (file_exists(file)) return true;

    if (try_name_only) {file = dir1 + name;}
    else               {file = dir1 + name; file += preext; file += ext;}
    
    return false;
  }
  
  
}
