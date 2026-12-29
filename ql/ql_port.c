/* QDOS files and job integration for UMoria. SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ql_port.h"

static char directory[48] = "win1_";
static char path[80];

char *ql_path(const char *name)
{
  strcpy(path, directory);
  strcat(path, name);
  return path;
}

int ql_init_paths(int *argc, char **argv)
{
  static const char *devices[] = {"win1_", "dos1_", "flp1_", "mdv1_"};
  unsigned int device;
  int arg;
  for (arg = 1; arg < *argc && argv[arg][0] == '-'; arg++) {
    if (argv[arg][1] == 'p' || argv[arg][1] == 'P') {
      const char *value = argv[arg] + 2;
      size_t length = strlen(value);
      if (length < 5 || length >= sizeof(directory) || value[length - 1] != '_')
        return -1;
      strcpy(directory, value);
      do {
        argv[arg] = argv[arg + 1];
      } while (++arg < *argc);
      --*argc;
      return 0;
    }
  }
  for (device = 0; device < sizeof devices / sizeof devices[0]; device++) {
    strcpy(directory, devices[device]);
    if (access(ql_path("moria_news"), F_OK) == 0)
      return 0;
  }
  strcpy(directory, devices[0]);
  return 0;
}

void user_name(char *name) { strcpy(name, "Player"); }

/* This QDOS job has no Unix signal delivery or shell subprocess. */
void init_signals(void) { }
void nosignals(void) { }
void signals(void) { }
