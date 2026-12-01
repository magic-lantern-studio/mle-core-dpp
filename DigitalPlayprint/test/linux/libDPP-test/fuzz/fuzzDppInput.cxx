/**
 * @file fuzzDppInput.cxx
 */
// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2025 Wizzer Works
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


// The fuzz target for the readers of Digital Playprint files. The first byte of
// an input selects what is read and the second is the byte order (bit 0, set
// for big endian); the rest of the input is the contents of the file:
//
//   0  a playprint, read the way a loader does (header, table of contents,
//      group, MediaRefs, set and scene)
//   1  an Actor Group chunk file (names and resolved chunk)
//   2  a Scene chunk file (resolved chunk)
//   3  a MediaRef chunk file (header, list, each MediaRef)
//   4  a Digital Workprint (text), through the table builder and the group and
//      scene writers of gengroup and genscene
//   5  a chunk file that is made into a playprint, by the writer of the chunk
//      that the first byte divided by 6 selects (0 group, 1 media, 2 set,
//      3 scene), so a seed for the set writer starts with 17
//
// The seeds are in seeds/, made by seeds/mkseeds.sh from the golden files.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <string>

#include <mle/Dpp.h>
#include <mle/DppActorGroupOutput.h>
#include <mle/DppGroup.h>
#include <mle/DppScene.h>
#include <mle/DppSceneOutput.h>
#include <mle/DwpFinder.h>
#include <mle/DwpGroup.h>
#include <mle/DwpInput.h>
#include <mle/DwpItem.h>
#include <mle/DwpScene.h>
#include <mle/agchk.h>
#include <mle/chktable.h>
#include <mle/mlMalloc.h>
#include <mle/mrefchk.h>
#include <mle/playprnt.h>
#include <mle/ppinput.h>
#include <mle/ppoutput.h>
#include <mle/scenechk.h>

static std::string g_dir;

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
	mleDppInit();
	char dir[] = "/tmp/fuzzDppInput.XXXXXX";
	if (! mkdtemp(dir))
		abort();
	g_dir = dir;
	return 0;
}

static bool writeBytes(const std::string &path, const uint8_t *data, size_t size)
{
	FILE *fp = fopen(path.c_str(), "wb");
	if (! fp)
		return false;
	bool ok = size == 0 || fwrite(data, 1, size, fp) == size;
	fclose(fp);
	return ok;
}

static int accept(void *, void *) { return TRUE; }

static int acceptMref(void *, void *data)
{
	MleMediaRefChunk *m = static_cast<MleMediaRefChunk *>(data);
	if (m->m_data)
		mlFree(m->m_data);
	m->m_data = NULL;
	return TRUE;
}

static bool needsSwap(bool big)
{
	const uint32_t one = 1;
	bool hostLittle = *(const uint8_t *)&one == 1;
	return big == hostLittle;
}

static void readPlayprint(const std::string &path, bool big)
{
	MleDppInput in(path.c_str());
	if (in.getFp() == NULL)
		return;
	in.setSwap(needsSwap(big));
	if (! in.begin(big ? MLE_DPP_FINDPPBE : MLE_DPP_FINDPPLE))
		return;
	in.readHeader(accept, NULL);
	in.readTOC(accept, NULL);
	in.readGroup(accept, NULL);
	if (in.beginMref(accept, NULL)) {
		in.readMedia(acceptMref, NULL);
		in.endMref(accept, NULL);
	}
	in.readSet(accept, NULL);
	in.readScene(accept, NULL);
}

static void readGroupChunk(const std::string &path, bool big)
{
	MleDppActorGroupChunk chunk(path.c_str(), ! big);
	if (! chunk.isValid())
		return;
	int count = chunk.countNames();
	const char *name = chunk.getNames();
	int n = 0;
	while (name && n < count) {
		name = chunk.nextName(name);
		n++;
	}
	int *indices = (int *)calloc(count > 0 ? count : 1, sizeof(int));
	int size = 0;
	const MlByte *resolved = chunk.resolveNames(&size, indices);
	if (resolved)
		mlFree((void *)resolved);
	free(indices);
}

static void readSceneChunk(const std::string &path, bool big)
{
	MleDppSceneChunk chunk(path.c_str(), ! big);
	if (! chunk.isValid())
		return;
	int size = 0;
	const unsigned char *resolved = chunk.loadChunk(&size);
	delete [] (unsigned char *)resolved;
}

static void readMrefChunk(const std::string &path, bool big)
{
	MleMrefChunkFile in(path.c_str(), MleChunkFile::READING);
	in.setSwap(needsSwap(big));
	MleChunkFileHeader header;
	MleMediaRefInfoChunk info;
	if (! in.begin(big ? MLE_DPP_FINDPPBE : MLE_DPP_FINDPPLE) || ! in.readHeader(&header) ||
	    ! in.beginList() || ! in.readInfo(&info))
		return;
	for (MlUInt i = 0; i < info.m_numMrefs && i < 1000; i++) {
		MleMediaRefChunk m;
		if (! in.readData(&m))
			return;
		mlFree(m.m_data);
	}
	in.endList();
	in.end();
}

// The chunk file is made into a playprint: the writers read the chunk file.
static void writePlayprint(const std::string &chunk, bool big, int kind)
{
	std::string pp = g_dir + "/out.dpp";
	MleDppChunkTable table;
	table.addEntry(CHUNK_GROUP, const_cast<char *>(chunk.c_str()), const_cast<char *>("group1"));
	table.addEntry(CHUNK_MEDIA, const_cast<char *>(chunk.c_str()), const_cast<char *>("image"));
	table.addEntry(CHUNK_SET, const_cast<char *>(chunk.c_str()), const_cast<char *>("set1"));
	table.addEntry(CHUNK_SCENE, const_cast<char *>(chunk.c_str()), const_cast<char *>("scene1"));

	MleDppOutput *dpp = new MleDppOutput(pp.c_str());
	dpp->setSwap(needsSwap(big));
	dpp->begin(big ? MLE_DPP_CREATEPPBE : MLE_DPP_CREATEPPLE);
	dpp->writeHeader();
	dpp->beginTOC(1);
	switch (kind % 4) {
		case 0: dpp->writeGroup(&table, 0); break;
		case 1: dpp->writeMedia(table.getFilename(1)); break;
		case 2: dpp->writeSet(table.getFilename(2)); break;
		case 3: dpp->writeScene(&table, 3); break;
	}
	dpp->endTOC();
	dpp->end();
	delete dpp;
}

// The path of gengroup and genscene. The workprint is text, and it ends at the
// first NUL byte.
static void generate(const uint8_t *data, size_t size, bool big)
{
	std::string text((const char *)data, size);

	// An Include reads the file that the input names, which is not what is
	// being tested and can block (a named pipe) or be very large.
	if (text.find("Include") != std::string::npos)
		return;

	MleDwpInput in;
	if (in.setBuffer(text.c_str()))
		return;
	MleDwpItem *root = MleDwpItem::readAll(&in);
	if (! root)
		return;

	if (in.getErrorCount() == 0) {
		char tags[] = "rehearsal", actor[] = "a.h", group[] = "g.h", scene[] = "s.h";

		MleDppActorGroupOutput::setOutputDirectory(g_dir.c_str());
		MleDppActorGroupOutput *out = new MleDppActorGroupOutput(root, FALSE, ! big, 0, NULL);
		if (out->init(tags, actor, group)) {
			out->setScalarFormat(ML_SCALAR_FLOAT);
			MleDwpFinder groupFinder(MleDwpGroup::typeId, NULL, 1);
			groupFinder.find(root);
			for (int i = 0; i < groupFinder.getNumItems(); i++) {
				// A keyword that names a class (Group, ...) used as a datatype makes
				// the loader of items register the class of the DWP again, and then
				// the item is not a MleDppGroup. That is open in mle-core-dwp (see
				// lsan.supp); the tools would cast it, the fuzzer skips it.
				if (! dynamic_cast<MleDppGroup *>(groupFinder.getItems()[i]))
					continue;
				if (((MleDppGroup *)groupFinder.getItems()[i])->write(out) != 0)
					out->closeFile();
			}
		}
		delete out;

		MleDppSceneOutput::setOutputDirectory(g_dir.c_str());
		MleDppSceneOutput *sceneOut = new MleDppSceneOutput(root, FALSE, ! big, 0, NULL);
		if (sceneOut->init(tags, scene)) {
			sceneOut->setScalarFormat(ML_SCALAR_FLOAT);
			MleDwpFinder sceneFinder(MleDwpScene::typeId, NULL, 1);
			sceneFinder.find(root);
			for (int i = 0; i < sceneFinder.getNumItems(); i++) {
				if (! dynamic_cast<MleDppScene *>(sceneFinder.getItems()[i]))
					continue;
				if (((MleDppScene *)sceneFinder.getItems()[i])->write(sceneOut) != 0)
					sceneOut->closeFile();
			}
		}
		delete sceneOut;
	}
	delete root;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 2)
		return 0;
	int mode = data[0] % 6;
	int kind = data[0] / 6;
	bool big = data[1] & 1;
	data += 2;
	size -= 2;

	if (mode == 4) {
		generate(data, size, big);
		return 0;
	}

	std::string path = g_dir + "/in.bin";
	if (! writeBytes(path, data, size))
		return 0;
	switch (mode) {
		case 0: readPlayprint(path, big); break;
		case 1: readGroupChunk(path, big); break;
		case 2: readSceneChunk(path, big); break;
		case 3: readMrefChunk(path, big); break;
		case 5: writePlayprint(path, big, kind); break;
	}
	return 0;
}
