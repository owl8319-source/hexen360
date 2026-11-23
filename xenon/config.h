// Hexen 360: the build settings Crispy Doom's CMake would normally generate from cmake/config.h.cin.

#ifndef HEXEN360_CONFIG_H
#define HEXEN360_CONFIG_H

#define PACKAGE_NAME "Crispy Doom"
#define PACKAGE_TARNAME "crispy-doom"
#define PACKAGE_VERSION "7.2"
// Hexen 360's own version, shown on the title screen (hexen/h2_main.c); keep CMakeLists.txt's VERSION the same.
#define HEXEN360_VERSION "0.1"
#define PACKAGE_STRING "Hexen 360 " HEXEN360_VERSION " (Crispy Doom 7.2)"
#define PROGRAM_PREFIX "crispy-"

// newlib has <dirent.h> and declares strcasecmp and strncasecmp in <strings.h>.
#define HAVE_DIRENT_H
#define HAVE_DECL_STRCASECMP 1
#define HAVE_DECL_STRNCASECMP 1

#endif
