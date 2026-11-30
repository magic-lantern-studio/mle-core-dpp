/** @defgroup MleDPPMaster Magic Lantern Digital Playprint Library API - Master */

/**
 * @file DppGenAnt.h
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
//  For information concerning this header file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

#ifndef __MLE_DPP_GENANT_H_
#define __MLE_DPP_GENANT_H_


// Include Magic Lantern header files.
#include <mle/mlTypes.h>
#include <mle/MleTemplate.h>

#include "mle/Dpp.h"

class MleDwpInput;
class MleDwpItem;

/**
 * This class is used to generate Apache Ant build files for Magic Lantern titles written in Java.
 */
class MleDppGenAnt
{
    // Declare member variables.

    private:

        MleDwpInput *m_wp;      // DWP input object for reader/writer.
        MleDwpItem  *m_root;    // Root of instantiated DWP.

    // Declare member functions.

    public:

        MleDppGenAnt(char *filename);

        virtual ~MleDppGenAnt(void);

		MlBoolean isError()
		{ return m_root == NULL; }

        MleDwpItem *getRoot(void)
		{ return(m_root); };

		/**
		 * @brief Get the number of errors found while reading the Digital Workprint.
		 *
		 * @return The number of errors is returned. Zero means the DWP was read
		 * without a problem.
		 */
        int getErrorCount(void);

        /**
         * @brief Write the Ant build file, build.target.xml, of the title.
         *
         * @return FALSE is returned if the template cannot be read or the
         * file cannot be written.
         */
        MlBoolean generateBuildFile(void);

		/**
		 * Override operator new.
		 *
		 * @param tSize The size, in bytes, to allocate.
		 */
		void* operator new(size_t tSize);

		/**
         * Override operator new.
         *
         * @param tSize The size, in bytes, to allocate.
         */
		void* operator new[](size_t tSize);

		/**
		 * Override operator delete.
		 *
		 * @param p A pointer to the memory to delete.
		 */
		void  operator delete(void *p);

		/**
         * Override operator delete array.
         *
         * @param p A pointer to the memory to delete.
         */
		void  operator delete[](void* p);

    private:

		// Hide the default constructor.
        MleDppGenAnt(void) {};

		// Read the Ant build file generator template. Returns FALSE if it cannot
		// be read.
        MlBoolean readAntTemplate(MleTemplate &pTemplate);
};


// Declare function prototypes.
void doGenAntActors(MleTemplateProcess *process, char *section, void *clientdata);

#endif /* __MLE_DPP_GENANT_H_ */
