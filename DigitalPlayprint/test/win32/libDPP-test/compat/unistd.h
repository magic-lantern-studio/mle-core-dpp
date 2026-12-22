// The parts of <unistd.h> that the DPP tests use, for Windows. CMake adds this
// directory to the include path of the Windows build only.

#ifndef _DPPTEST_WIN32_UNISTD_H_
#define _DPPTEST_WIN32_UNISTD_H_

#include <direct.h>
#include <io.h>
#include <process.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>

#ifndef R_OK
#define R_OK 4
#define W_OK 2
// Windows has no execute permission, so this only checks that the file exists.
#define X_OK 0
#define F_OK 0
#endif

#ifndef SIGKILL
#define SIGKILL 9
#define SIGALRM 14
#endif

#define getpid _getpid

// A test that needs a directory that cannot be written skips itself for the
// root user. Windows ignores the mode of a directory, so it is skipped here too.
inline int geteuid() { return 0; }

// Windows makes a directory without permissions.
inline int mkdir(const char *path, int) { return _mkdir(path); }

// In code that runInChild() runs, _exit() ends that code and not the process,
// which goes on to the next child of the same test (see testSupportWin32.cxx).
namespace dpptest { [[noreturn]] void childExit(int status); }
#define _exit(status) ::dpptest::childExit(status)

unsigned int sleep(unsigned int seconds);
int setenv(const char *name, const char *value, int overwrite);
int unsetenv(const char *name);

#endif /* _DPPTEST_WIN32_UNISTD_H_ */
