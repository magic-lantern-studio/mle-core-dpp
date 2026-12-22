// Include the Python headers.
//
// In a Debug build of Visual Studio, Python.h would link pythonXY_d.lib, which
// a standard Python installation does not have. The tools embed the release
// Python in every configuration.

#ifndef _DPPPYTHON_H_
#define _DPPPYTHON_H_

#if defined(_MSC_VER) && defined(_DEBUG)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef _DEBUG
#include <Python.h>
#define _DEBUG 1
#else
#include <Python.h>
#endif

#endif /* _DPPPYTHON_H_ */
