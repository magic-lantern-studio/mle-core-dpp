/** @defgroup MleDPPMaster Magic Lantern Digital Playprint Library API - Master */

/**
 * @file DppGenAnt.cpp
 * @ingroup MleDPPMaster
 *
 * Magic Lantern Digital Playprint Library API.
 */


// COPYRIGHT_BEGIN
//
// Copyright (c) 2015-2025 Wizzer Works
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
//  For information concerning this source file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

// Include system header files.
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

// Include Magic Lantern header files.
#include <mle/mlConfig.h>
#include <mle/mlExpandFilename.h>
#include <mle/MleTemplate.h>
#include <mle/mlMalloc.h>
#include <mle/mlAssert.h>

// Include Magic Lantern Digital Workprint header files.
#include "mle/DwpInput.h"
#include "mle/DwpItem.h"
#include "mle/DwpActorDef.h"
#include "mle/DwpDelegateBinding.h"
#include "mle/DwpForumDef.h"
#include "mle/DwpFinder.h"

// Include Magic Lantern Digital Playprint header files.
#include "mle/Dpp.h"

// Include Magic Lantern Mastering Library header files.
#include "mle/DppGenAnt.h"


MleDppGenAnt::MleDppGenAnt(char *filename)
{
    // Initialize Digital Workprint and Playprint toolkit.
    mleDppInit();

    // Create a new DWP input object.
    m_wp = new MleDwpInput;
    MLE_ASSERT(m_wp);

    // Open the DWP
    if ( m_wp->openFile(filename) )
	{
		m_root = NULL;
		return;
    }

    // Read in the entire DWP.
    m_root = MleDwpItem::readAll(m_wp);
    MLE_ASSERT(m_root);
}

int MleDppGenAnt::getErrorCount(void)
{
    return m_wp ? m_wp->getErrorCount() : 0;
}

MleDppGenAnt::~MleDppGenAnt()
{
    // XXX -- should close the DWP here; however, there is no API for this.
}

/*
 * readAntTemplate
 *
 * This code reads in the mastering Ant build file template, wherever it might be.
 * It returns FALSE, after reporting why, if the template cannot be read.
 */

MlBoolean MleDppGenAnt::readAntTemplate(MleTemplate &pTemplate)
{
    char *filename;
    MlBoolean status = TRUE;

    filename = mlFilenameExpand(MLE_TITLE_ANT_TEMPLATE);
    if (filename == NULL)
        return FALSE;

    // A template that cannot be read is an error: there is nothing to make
    // a build file from.
    if (pTemplate.read(filename) < 0)
	{
        perror(filename);
        status = FALSE;
    }

    mlFree(filename);

    return status;
}


/*
 * generateBuildFile
 */
MlBoolean MleDppGenAnt::generateBuildFile()
{
    // Read code generation template.
    MleTemplate pTemplate;
    if (! readAntTemplate(pTemplate))
        return FALSE;

    MleTemplateBindings *pGBindings = new MleTemplateBindings();
    time_t clock = time(0);
    char *ptime, *pnl;
    ptime = ctime(&clock);
    if ((pnl=strrchr(ptime, '\n')) != NULL ) {
        *pnl = 0;
    }
    pGBindings->defineConstant("DATE", ptime);
    pTemplate.setGlobalBindings(pGBindings);

    MleTemplateBindingCallback doGenAntActors;
    pGBindings->defineCallback("DO_ACTORS", doGenAntActors, (void *)m_root);

    // Generate the Ant build file.
    MleTemplateProcess *pProcess;
    const char *pfilename = "build.target.xml";
    FILE *fd;
    if ( (fd = fopen(pfilename, "w")) == NULL )
	{
        perror(pfilename);
        return FALSE;
    }
    pGBindings->defineConstant("FILENAME", pfilename);
    pProcess = new MleTemplateProcess("MASTERING_ANT", &pTemplate, NULL, fd);

	// Process the template.
    pProcess->go();

	// Clean up.
    fclose(fd);
    delete pProcess;

    return TRUE;
}


void *
MleDppGenAnt::operator new(size_t tSize)
{
	void *p = mlMalloc(tSize);
	return p;
}


void
MleDppGenAnt::operator delete(void *p)
{
	mlFree(p);
}


void*
MleDppGenAnt::operator new[](size_t tSize)
{
    void* p = mlMalloc(tSize);
    return p;
}


void
MleDppGenAnt::operator delete[](void* p)
{
    mlFree(p);
}


void doGenAntActors(MleTemplateProcess *ptp, char *section, void *data)
{
    MleDwpItem *root = (MleDwpItem *)data;
    MleDwpFinder finder;
    MleTemplateBindings pLBindings;

    finder.setType(MleDwpActorDef::typeId);
    finder.setFindAll(1);
    finder.find(root);
    int numItems = finder.getNumItems();
    MleDwpActorDef **items = (MleDwpActorDef **)finder.getItems();

    MleTemplateProcess pProcess(
		section, ptp->getTemplate(), &pLBindings, ptp->getFileDescriptor());
    for ( int i=0 ; i<numItems ; i++ )
	{
		MleDwpActorDef *actorDef = items[i];
        pLBindings.defineConstant("NAME_STRING", (char *)(actorDef->getName()));
        pProcess.go();
    }
}
