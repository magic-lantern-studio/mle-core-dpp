/** @defgroup MleDPPMaster Magic Lantern Digital Playprint Library API - Master */

/**
 * @file pymain.cpp
 * @ingroup MleDPPMaster
 *
 * Playprint layout script interpreter
 *
 * This is a Python-based  interpreter for playprint layout commands.
 * It operates in two passes - first collecting the names of the chunks
 * to place into the playprint and building the TOC, then writing the
 * chunks to the playprint.
 *
 * This code is structured so that it can write multiple playprints from
 * a single script.
 */

// COPYRIGHT_BEGIN
//
// Copyright (c) 2021-2025 Wizzer Works
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//  For information concerning this source code, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END


// Include Python header files.
#include "dpppython.h"

// Include system header files.
#ifdef _WINDOWS
#include <windows.h>
#else
#include <unistd.h>
#endif
#include <stdio.h>
#include <string.h>
#include <errno.h>

// Include Magic Lantern header files.
#ifdef _WINDOWS
#include <mle/mlGetOpt.h>
#include <mle/MleWin32Path.h>
#else
#include <unistd.h>
#include <mle/MleLinuxPath.h>
#endif
#include <mle/mlMalloc.h>
#include <mle/mlFileio.h>
#include <mle/mlReadFile.h>
#include <mle/mlConfig.h>
#include <mle/MlePath.h>

#include "pplayout.h"
#include "DppLayoutManager.h"

const char *usage_str = "\
Syntax:   gendpp  [-b|-l] [-j <package> | -c] [-d <dir>] [-s <dir>]\n\
                  <tags> <workprint> <script>\n\
\n\
          -b            Use Big Endian byte ordering\n\
          -l            Use Little Endian byte ordering\n\
          -c            Generate C++ compliant files (default)\n\
          -j <package>  Generate Java compliant files\n\
          -d <dir>      Directory where ouput is generated\n\
          -s <dir>      Directory where resources can be found,\n\
                        relative to script commands\n\
          <tags>        Digital Workprint tags\n\
          <workprint>   Digital Workprint\n\
          <script>      Playprint Layout Script\n\
\n\
Function: Generate Magic Lantern Digital Playprint.\n\
\n\
In addition to generating the DPP, gendpp will generate the code\n\
necessary for finding the location of each chunk in the playprint.\n";

// Declare forward references to local procedures.
static char *readFileToMemory(char *, int *);

// Declare external references.
extern "C" PyObject *PyInit_dpp(void);
extern void endPlayprint();

//
// Get a canonical path definition for the specified input.
//
#ifdef _WINDOWS
static char *getCanonicalPath(char *path)
{
    char *cpath = NULL;
    MleWin32Path *wpath = new MleWin32Path((MlChar *)path, true);
    cpath = strdup((char *)wpath->getPath());
    delete wpath;
    return cpath;
}
#else
static char *getCanonicalPath(char *path)
{
    return strdup(path);
}
#endif /* _WINDOWS */

//
// Parse command line arguments
//
static int parseArgs(int argc, char *argv[], LayoutState *state)
{
    int c, errflg;
    extern char *optarg;
    extern int optind;

    errflg = 0;
    while ((c = getopt(argc, argv, "blcj:d:s:")) != EOF ) {
        switch (c) {
          case 'b':
            // Big Endian.
            state->m_byteOrder = FALSE;
            break;
          case 'l':
            // Little Endian
            state->m_byteOrder = TRUE;
            break;
          case 'j':
            // Generate code for Java programming language.
            state->m_language = TRUE;
            state->m_package = optarg;
            break;
          case 'c':
            // Generate code for C++ programming language.
            state->m_language = FALSE;
            break;
          case 'd':
            state->m_outputDir = optarg;
            break;
          case 's':
            state->m_inputDir = optarg;
            break;
          case '?':
            errflg++;
        }
    }

    for ( ; optind < argc; optind++) {
        if (! state->m_tags) {
            state->m_tags = strdup(argv[optind]);
        } else if (! state->m_workprint) {
            state->m_workprint = getCanonicalPath(argv[optind]);
        } else if (! state->m_scriptfile) {
            state->m_scriptfile = strdup(argv[optind]);
        } else {
            fprintf(stderr,"%s\n",usage_str);
            return FALSE;
        }
    }

    // If there is no specified tags or scriptfile, complain.
    if (state->m_tags == nullptr ||
        state->m_workprint == nullptr ||
        state->m_scriptfile == nullptr ||
        ((state->m_language == TRUE) && (state->m_package == nullptr)))
    {
        fprintf(stderr,"%s\n", usage_str);
        return FALSE;
    }

    return TRUE;
}

//
// Application initialization and script interpretation.
//
// Remove the files that the script has generated so far.
static void removeOutputs(LayoutState *state)
{
    // Closing the playprint writer closes its file.
    if (state->m_dpp != nullptr) {
        delete state->m_dpp;
        state->m_dpp = nullptr;
    }
    if (state->m_codefd != nullptr) {
        mlFClose(state->m_codefd);
        state->m_codefd = nullptr;
    }
    if (state->m_headerfd != nullptr) {
        mlFClose(state->m_headerfd);
        state->m_headerfd = nullptr;
    }
    if (state->m_playprint != nullptr)
        remove(state->m_playprint);

    // Every code file that the script has generated, not only the last one.
    DppLayoutManager::getInstance()->removeGeneratedFiles();
}


int main(int argc, char *argv[])
{
    LayoutState *state = nullptr;
#if USE_PYTHON_SIMPLE_STRING
    char *script = nullptr;
    size_t scriptSize = 0;
#endif /* USE_PYTHON_SIMPLE_STRING */

    // Initialize the playprint layout state.
    state = (LayoutState *)mlMalloc(sizeof(LayoutState));
    if (state == NULL) {
        fprintf(stderr, "Error: Unable to initialize Digital Playprint layout.\n");
        exit(1);
    } else {
        state->m_commandName = argv[0];
        state->m_byteOrder = FALSE;
        state->m_workprint = nullptr;
        state->m_playprint = nullptr;
        state->m_outputDir = nullptr;
        state->m_inputDir = nullptr;
        state->m_codefile = nullptr;
        state->m_chunks = new MleDppChunkTable();
        state->m_scriptfile = nullptr;
        state->m_codefd = nullptr;
        state->m_headerfd = nullptr;
        state->m_tmplate = nullptr;
        state->m_dpp = nullptr;
        state->m_root = nullptr;
        state->m_tags = nullptr;
        state->m_language = FALSE;
        state->m_package = nullptr;
    }

    DppLayoutManager *mgr = DppLayoutManager::getInstance();
    mgr->setState(state);

    // Parse arguments.
    if (! parseArgs(argc, argv, state) ) {
        exit(1);
    }
    if (state->m_outputDir == nullptr)
        state->m_outputDir = strdup(".");

    //__asm int 3h

    // Read in the script file...
#if USE_PYTHON_SIMPLE_STRING
    MlePath *scriptFile = nullptr;
#if _WINDOWS
    scriptFile = new MleWin32Path((MlChar *)(state->m_scriptfile), true);
#else /* ! _WINDOWS */
    scriptFile = new MleLinuxPath((MlChar *)state->m_scriptfile, true);;
#endif

#if 0
    if ((script = readFileToMemory((char *)scriptFile->getPlatformPath(), &scriptSize)) == NULL ) {
        perror(state->m_scriptfile);
        exit(2);
    }
#else
    if ((script = mlReadFile((char*)scriptFile->getPlatformPath(), TRUE, TRUE, 0, &scriptSize)) == NULL) {
        perror(state->m_scriptfile);
        exit(1);
    }
#endif /* 0 */
    if (scriptFile != NULL)
        delete scriptFile;
#endif /* USE_PYTHON_SIMPLE_STRING */

    // Setup Python and execute sript...
    // Add the built-in module, before Py_Initialize.
    if (PyImport_AppendInittab("dpp", PyInit_dpp) == -1) {
        fprintf(stderr, "Error: could not extend in-built modules table.\n");
        exit(1);
    }

    // Initialize Python interpreter.
    Py_Initialize();

    // Call python command script.
    //PyRun_SimpleString("print('Hello World from Embedded Python!!!')");
#if _WINDOWS
    FILE* fp = mlFOpen(state->m_scriptfile, "r");
#else
    FILE *fp = mlFOpen(state->m_scriptfile, "r");
#endif
    if (fp == NULL) {
        fprintf(stderr, "Error: could not open script file %s: %s\n",
                state->m_scriptfile, strerror(errno));
        exit(1);
	}
    int scriptStatus = 0;
#if USE_PYTHON_SIMPLE_STRING
    if (PyRun_SimpleString(script) != 0) {
        fprintf(stderr, "Error: could not execute script file %s\n",
                state->m_scriptfile);
        scriptStatus = 1;
	}
#else /* ! USE_PYTHON_SIMPLE_STRING */
	// Note: PyRun_SimpleFile() does not work on Windows with a binary file pointer.
    // The script failed if this is not 0. The error has been reported.
    scriptStatus = PyRun_SimpleFile(fp, state->m_scriptfile);
    if (scriptStatus != 0) {
        fprintf(stderr, "Error: script %s failed\n", state->m_scriptfile);
    }
#endif
    
    // Terminate Python interpreter.
    Py_Finalize();

    // Check for more chunks cached.  This would happen if the script
    // ommitted a final endplayprint command, or simply used the -o
    // option to specify the output file. A playprint is not written
    // from a script that failed.

    if (scriptStatus == 0 && state->m_chunks->getUsed() > 0) {
        endPlayprint();
    }

    // A script that made no playprint did not do its job.
    if (scriptStatus == 0 && state->m_playprint == NULL && state->m_chunks->getUsed() == 0) {
        fprintf(stderr, "Error: script %s did not make a playprint\n",
                state->m_scriptfile);
        scriptStatus = 1;
    }

    // A script that failed leaves no output: the playprint and the generated
    // code files are removed, as they are empty or only partly written.
    if (scriptStatus != 0) {
        removeOutputs(state);
    }

    // Clean up state.
    if (state->m_root != nullptr) delete state->m_root;
    if (state->m_tags != nullptr) mlFree(state->m_tags);
    if (state->m_workprint != nullptr) mlFree(state->m_workprint);
    if (state->m_scriptfile != nullptr) mlFree(state->m_scriptfile);
    if (state->m_chunks != NULL) delete state->m_chunks;
    if (state != nullptr) mlFree(state);
#if USE_PYTHON_SIMPLE_STRING
    mlFree(script);
#endif /* USE_PYTHON_SIMPLE_STRING */
	mlFClose(fp);
    
    return scriptStatus != 0 ? 1 : 0;
}

//
// Read the entire script file into memory.
//    Input parameter:  filename == NULL, read from stdin
//                      filename == "-", read from stdin
//    Output Parameter: size will contain the number of bytes read.
//

#define READ_CHUNK_SIZE 4096

static char *readFileToMemory(char *filename, int *size)
{
    FILE *ifd;
    int closeMe;
    char *data;
    int length, used, allocked;

    if (filename == NULL || strcmp(filename,"-") == 0 ) {
        ifd = stdin;
        closeMe = 0;
    } else {
#if _WINDOWS
        if ((ifd = mlFOpen(filename, "rb")) == NULL) {
            return NULL;
        }
#else
        if ((ifd = mlFOpen(filename, "r")) == NULL ) {
            return NULL;
        }
#endif
        closeMe = 1;
    }

    size_t chunkSize = READ_CHUNK_SIZE * sizeof(char);
    data = (char *) mlMalloc(chunkSize);
    allocked = chunkSize;
    used = 0;
    while ((length = mlFRead(data + used, sizeof(char), chunkSize, ifd)) > 0) {
        used += length;
        allocked += chunkSize;
        data = (char *) mlRealloc(data, allocked);
    }

    if (closeMe) {
        mlFClose(ifd);
    }

    memset(data + used, 0, allocked - used);
    if (used != allocked) {
        data = (char *) mlRealloc(data, used * sizeof(char));
    }

    if (size != NULL) {
        *size = used;
    }

    return data;
}
