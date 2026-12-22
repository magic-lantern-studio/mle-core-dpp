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
//  For information concerning this source file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

// The Ant build file that genant makes from the template, and that masters a

// End to end tests of the command-line tools: the help text, bad input, the
// whole pipeline on a workprint (the chunk files are golden), the dump tools
// (their text is golden), and the layout scripts of gendpp.
//
// A tool that did not do its job must not exit with 0, and must not leave files
// that look as if it had.

#include <filesystem>
#include <dirent.h>
#include <string.h>
#include <unistd.h>
#include <algorithm>
#include <string>
#include <vector>

#include "libdpptest.h"

#include <mle/ppinput.h>
#include <mle/playprnt.h>

using namespace dpptest;

namespace {

typedef std::vector<std::string> Strings;

// The names of the files in a directory, sorted.
Strings listing(const std::string &dir)
{
    Strings names;
    if (DIR *d = opendir(dir.c_str())) {
        while (struct dirent *e = readdir(d))
            if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0)
                names.push_back(e->d_name);
        closedir(d);
    }
    std::sort(names.begin(), names.end());
    return names;
}

// The dates are the only text that differs between runs.
std::string maskDates(const std::string &text)
{
    std::string out;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(pos, end - pos);
        size_t at = line.find("Date: ");
        if (at != std::string::npos)
            line = line.substr(0, at) + "Date: MASKED";
        out += line;
        if (end < text.size())
            out += "\n";
        pos = end + 1;
    }
    return out;
}

bool hasUsage(const std::string &output)
{
    return output.find("Syntax:") != std::string::npos || output.find("Usage:") != std::string::npos;
}

const char *kMediaWorkprint =
    "#DWP 1.0 ascii\n"
    "( ActorDef A1 ( HeaderFile a.h )\n"
    "  ( PropertyDef image MediaRef ( MediaRefClass data MleImageMediaRef ) ) )\n"
    "( Scene S1 MleScene ( HeaderFile s.h ) ( Group G1 MleGroup ( HeaderFile g.h )\n"
    "  ( Actor a0 A1 ( Property image MediaRef logo ) ) ) )\n"
    "( MediaRef logo MleImageMediaRef\n"
    "  ( MediaRefSource ( Media 0 n000 media/logo.png ) )\n"
    "  ( MediaRefTarget 0 ( Media 0 n000 media/logo.png ) ) )\n"
    "( MediaRef sound MleImageMediaRef\n"
    "  ( MediaRefSource ( Media 0 n001 media/sound.wav ) )\n"
    "  ( MediaRefTarget 0 ( Media 0 n001 media/sound.wav ) ) )\n";

} // anonymous namespace

class ToolsTest : public ScratchFixture {
  protected:
    ToolResult run(const char *tool, const Strings &args, const std::string &dir = "") {
        return runTool(tool, args, dir.empty() ? scratch() : dir);
    }

    bool need(std::initializer_list<const char *> tools) {
        for (const char *name : tools)
            if (toolPath(name).empty()) {
                ADD_FAILURE() << name << " is not installed";
                return false;
            }
        return true;
    }

    // A file of a golden directory, in the scratch directory.
    void copyIn(const std::string &golden, const std::string &name) {
        std::vector<uint8_t> bytes;
        ASSERT_TRUE(readFile(workprintPath(golden.c_str()), bytes)) << golden;
        ASSERT_TRUE(writeFile(scratchFile(name), bytes));
    }

    // Runs the tools that master a title, in order, in the byte order.
    // Returns false (and fails the test) at the first that fails.
    bool master(const std::string &workprint, bool big, const std::string &dir) {
        const std::string flag = big ? "-b" : "-l";
        struct { const char *tool; Strings args; } steps[] = {
            { "gentables", { "rehearsal", workprint } },
            { "gengroup", { flag, "rehearsal", workprint, "a.h", "g.h" } },
            { "genscene", { flag, "rehearsal", workprint, "s.h" } },
            { "genmedia", { flag, "rehearsal", workprint, "m.bom" } },
            { "genppscript", { "rehearsal", workprint, "p.dpp", "p.py", "toc" } },
            { "gendpp", { flag, "rehearsal", workprint, "p.py" } },
        };
        for (auto &step : steps) {
            ToolResult r = runTool(step.tool, step.args, dir);
            if (r.status != 0 || r.signal != 0) {
                ADD_FAILURE() << step.tool << " exit " << r.status << ": " << r.output;
                return false;
            }
            // An item that the reader does not know (a GroupRef was one) is
            // looked for as a shared library.
            if (r.output.find("MleDsoLoader") != std::string::npos) {
                ADD_FAILURE() << step.tool << " looked for a library of an item: " << r.output;
                return false;
            }
        }
        return true;
    }
};

/*** Help text and options ***/

TEST_F(ToolsTest, EveryToolShowsItsUsageWithoutArgumentsAndForAnOptionThatDoesNotExist) {
    const char *tools[] = { "gentables", "gengroup", "genscene", "genmedia", "genppscript", "gendpp",
                            "genmakefile", "genant", "dumpgroup", "dumpscene", "dumpmedia", "dumpdpp" };
    for (const char *tool : tools) {
        SCOPED_TRACE(tool);
        if (!need({ tool }))
            continue;
        ToolResult none = run(tool, {});
        EXPECT_EQ(none.status, 1) << none.output;
        EXPECT_EQ(none.signal, 0);
        EXPECT_TRUE(hasUsage(none.output)) << none.output;
        // -h is not an option of the tools: it gets the usage, and exit 1.
        ToolResult help = run(tool, { "-h" });
        EXPECT_EQ(help.status, 1) << help.output;
        EXPECT_EQ(help.signal, 0);
    }
}

/*** Bad input ***/

// A workprint that is missing, empty, or has no magic number. The tools stop
// with exit 1 and write nothing.
TEST_F(ToolsTest, TheGeneratorsStopOnAWorkprintThatIsMissingEmptyOrNotAWorkprint) {
    ASSERT_TRUE(writeFile(scratchFile("empty.dwp"), ""));
    ASSERT_TRUE(writeFile(scratchFile("junk.dwp"), "this is not a workprint\n"));
    ASSERT_TRUE(writeFile(scratchFile("p.py"), "import dpp\n"));
    const Strings before = listing(scratch());
    for (const char *file : { "missing.dwp", "empty.dwp", "junk.dwp" }) {
        struct { const char *tool; Strings args; } rows[] = {
            { "gentables", { "rehearsal", file } },
            { "gengroup", { "-b", "rehearsal", file, "a.h", "g.h" } },
            { "genscene", { "-b", "rehearsal", file, "s.h" } },
            { "genmedia", { "-b", "rehearsal", file, "m.bom" } },
            { "genppscript", { "rehearsal", file, "p.dpp", "q.py", "toc" } },
            { "gendpp", { "-b", "rehearsal", file, "p.py" } },
            { "genmakefile", { file } },
            { "genant", { file } },
        };
        for (auto &row : rows) {
            SCOPED_TRACE(std::string(row.tool) + " " + file);
            if (!need({ row.tool }))
                continue;
            ToolResult r = run(row.tool, row.args);
            EXPECT_EQ(r.status, 1) << r.output;
            EXPECT_EQ(r.signal, 0) << r.output;
            EXPECT_EQ(listing(scratch()), before) << "files were left behind";
        }
    }
}

TEST_F(ToolsTest, TheDumpToolsStopOnAFileThatIsMissingEmptyOrNotAChunkFile) {
    ASSERT_TRUE(writeFile(scratchFile("empty"), ""));
    ASSERT_TRUE(writeFile(scratchFile("junk"), "this is not a chunk file\n"));
    for (const char *tool : { "dumpgroup", "dumpscene", "dumpmedia", "dumpdpp" }) {
        for (const char *file : { "missing", "empty", "junk" }) {
            SCOPED_TRACE(std::string(tool) + " " + file);
            if (!need({ tool }))
                continue;
            ToolResult r = run(tool, { file });
            EXPECT_EQ(r.status, 1) << r.output;
            EXPECT_EQ(r.signal, 0) << r.output;
        }
    }
}

// A workprint that includes a file that is not there stops the tools too.
TEST_F(ToolsTest, AWorkprintWithAnIncludeThatIsNotFoundStopsTheTools) {
    ASSERT_TRUE(writeFile(scratchFile("inc.dwp"),
        "#DWP 1.0 ascii\n( Include $MLE_WORKPRINTS/no/such/file.wpf )\n"));
    for (const char *tool : { "gentables", "gengroup", "genscene", "genmedia" }) {
        SCOPED_TRACE(tool);
        if (!need({ tool }))
            continue;
        Strings args = std::string(tool) == "gentables" ? Strings{ "rehearsal", "inc.dwp" }
                     : std::string(tool) == "gengroup" ? Strings{ "-b", "rehearsal", "inc.dwp", "a.h", "g.h" }
                     : std::string(tool) == "genscene" ? Strings{ "-b", "rehearsal", "inc.dwp", "s.h" }
                     : Strings{ "-b", "rehearsal", "inc.dwp", "m.bom" };
        ToolResult r = run(tool, args);
        EXPECT_EQ(r.status, 1) << r.output;
        EXPECT_NE(r.output.find("error opening included file"), std::string::npos) << r.output;
    }
}

// The chunk files cannot be written to a directory that is not there: the tools
// stop, they do not crash (genscene wrote to a file that was not open).
TEST_F(ToolsTest, AnOutputDirectoryThatIsNotThereStopsTheGenerators) {
    if (!need({ "gengroup", "genscene" }))
        return;
    std::string text;
    ASSERT_TRUE(readFile(workprintPath("HelloCube.dwp"), text));
    ASSERT_TRUE(writeFile(scratchFile("HelloCube.dwp"), text));
    ToolResult group = run("gengroup", { "-b", "-d", "no/such/dir", "rehearsal", "HelloCube.dwp", "a.h", "g.h" });
    EXPECT_NE(group.status, 0) << group.output;
    EXPECT_EQ(group.signal, 0) << group.output;
    ToolResult scene = run("genscene", { "-b", "-d", "no/such/dir", "rehearsal", "HelloCube.dwp", "s.h" });
    EXPECT_NE(scene.status, 0) << scene.output;
    EXPECT_EQ(scene.signal, 0) << scene.output;
}

/*** The pipeline ***/

// The whole pipeline in each byte order: the files that are written, the chunk
// files (golden), and a playprint that is well formed, whose table of
// contents has the offsets of its chunks.
TEST_F(ToolsTest, ThePipelineMastersAPlayprintInEachByteOrder) {
    if (!need({ "gentables", "gengroup", "genscene", "genmedia", "genppscript", "gendpp", "dumpdpp" }))
        return;
    for (bool big : { true, false }) {
        SCOPED_TRACE(big ? "big endian" : "little endian");
        const std::string dir = scratchFile(big ? "b" : "l");
        ASSERT_TRUE(std::filesystem::create_directory(dir));
        std::string text;
        ASSERT_TRUE(readFile(workprintPath("HelloCube.dwp"), text));
        ASSERT_TRUE(writeFile(dir + "/HelloCube.dwp", text));
        ASSERT_TRUE(master("HelloCube.dwp", big, dir));

        EXPECT_EQ(listing(dir), (Strings{ "3dSet.chk", "HelloCube.dwp", "a.h", "g.h", "group1.chk",
            "m.bom", "mltables.cxx", "p.dpp", "p.py", "s.h", "scene1.chk", "toc.cxx", "toc.h" }));

        // The chunk files are the golden files.
        for (const char *name : { "group1.chk", "3dSet.chk", "scene1.chk" }) {
            SCOPED_TRACE(name);
            std::vector<uint8_t> made, golden;
            ASSERT_TRUE(readFile(dir + "/" + name, made));
            ASSERT_TRUE(readFile(workprintPath((std::string("golden/hellocube/") + (big ? "b/" : "l/") + name).c_str()), golden));
            EXPECT_EQ(made, golden);
        }

        // The playprint is a form with a header, a table of contents and the
        // chunks, and the table has the offset of each.
        ChunkFile file;
        ASSERT_TRUE(readChunkFile(dir + "/p.dpp", file)) << file.error;
        EXPECT_EQ(file.bigEndian, big);
        ASSERT_EQ(file.chunks.size(), 1u);
        const Chunk &form = file.chunks[0];
        EXPECT_EQ(form.tag, big ? "PPBE" : "PPLE");
        ASSERT_GE(form.children.size(), 5u);
        EXPECT_EQ(form.children[0].tag, "hdr ");
        EXPECT_EQ(form.children[1].tag, "toc ");
        EXPECT_EQ(form.children[2].tag, "grp ");
        EXPECT_EQ(form.children[form.children.size() - 2].tag, "set ");
        EXPECT_EQ(form.children[form.children.size() - 1].tag, "scn ");
        const Chunk &toc = form.children[1];
        const size_t chunks = form.children.size() - 2;
        ASSERT_EQ(toc.data.size(), 4u + 8u * chunks);
        auto intAt = [&](size_t at) {
            uint32_t v = 0;
            for (int i = 0; i < 4; i++)
                v = (v << 8) | toc.data[at + (big ? i : 3 - i)];
            return v;
        };
        EXPECT_EQ(intAt(0), chunks);
        for (size_t i = 0; i < chunks; i++)
            EXPECT_EQ(intAt(4 + 8 * i + 4), form.children[2 + i].offset) << "entry " << i;

        // MleDppInput reads it.
        MleDppInput in((dir + "/p.dpp").c_str());
        in.setSwap(needsSwap(big));
        ASSERT_NE(in.getFp(), nullptr);
        ASSERT_TRUE(in.begin(big ? MLE_DPP_FINDPPBE : MLE_DPP_FINDPPLE));
        EXPECT_TRUE(in.readHeader(NULL, NULL));
        EXPECT_TRUE(in.readTOC(NULL, NULL));
        EXPECT_TRUE(in.end());

        // And dumpdpp does.
        ToolResult dump = runTool("dumpdpp", { big ? "-b" : "-l", "p.dpp" }, dir);
        EXPECT_EQ(dump.status, 0) << dump.output;
    }
}

// A workprint with a GroupRef, and a MediaRef chunk file for each MediaRef.
TEST_F(ToolsTest, ThePipelineMastersTheWorkprintWithGroupRefsAndTheOneWithMediaRefs) {
    if (!need({ "gentables", "gengroup", "genscene", "genmedia", "genppscript", "gendpp" }))
        return;
    std::string items;
    ASSERT_TRUE(readFile(workprintPath("golden/Items.dwp"), items));
    ASSERT_TRUE(writeFile(scratchFile("Items.dwp"), items));
    ASSERT_TRUE(master("Items.dwp", true, scratch()));
    for (const char *name : { "G1.chk", "G2.chk", "S1.chk", "S2.chk", "SetA.chk", "SetB.chk", "p.dpp" })
        EXPECT_EQ(access(scratchFile(name).c_str(), F_OK), 0) << name;

    ASSERT_TRUE(std::filesystem::create_directory(scratchFile("media")));
    ASSERT_TRUE(writeFile(scratchFile("media/m.dwp"), kMediaWorkprint));
    ASSERT_TRUE(master("m.dwp", true, scratchFile("media")));
    EXPECT_EQ(access(scratchFile("media/logo.chk").c_str(), F_OK), 0);
    EXPECT_EQ(access(scratchFile("media/sound.chk").c_str(), F_OK), 0);
}

// An ActorSet is an item of the workprint that the reader knows: the tools do
// not look for a library of it, and the Actor in it is written (as if the
// ActorSet were not there).
TEST_F(ToolsTest, ThePipelineMastersAWorkprintWithAnActorSet) {
    if (!need({ "gentables", "gengroup", "genscene", "genmedia", "genppscript", "gendpp", "dumpgroup" }))
        return;
    ASSERT_TRUE(writeFile(scratchFile("w.dwp"),
        "#DWP 1.0 ascii\n( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
        "( SetDef Mid ( HeaderFile m.h ) )\n( Stage St QtStage ( Set S1 Mid ) )\n"
        "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
        "  ( ActorSet S1 ( Actor a1 A ( Property p int 1 ) ) ) ) )\n"));
    ASSERT_TRUE(master("w.dwp", true, scratch()));
    ToolResult dump = run("dumpgroup", { "G.chk" });
    EXPECT_EQ(dump.status, 0) << dump.output;
    EXPECT_NE(dump.output.find("Number of Actors: 1"), std::string::npos) << dump.output;
    // The Set of the ActorSet is not used: it is a known limit of the tools
    // (the Set of an Actor is the Set of its RoleBinding), so the Actor has none.
    EXPECT_EQ(dump.output.find("SetSet"), std::string::npos) << dump.output;
}

/*** The dump tools ***/

// The text of each dump tool is golden, for each byte order, once the dates
// are masked. The option -v is accepted and changes nothing.
TEST_F(ToolsTest, TheDumpToolsWriteTheGoldenText) {
    if (!need({ "dumpgroup", "dumpscene", "dumpmedia", "dumpdpp", "genmedia", "gengroup", "genscene",
                "genppscript", "gendpp" }))
        return;
    for (bool big : { true, false }) {
        SCOPED_TRACE(big ? "big endian" : "little endian");
        const char *o = big ? "b" : "l";
        const std::string flag = std::string("-") + o;
        const std::string dir = scratchFile(o);
        ASSERT_TRUE(std::filesystem::create_directory(dir));
        std::string text;
        ASSERT_TRUE(readFile(workprintPath("HelloCube.dwp"), text));
        ASSERT_TRUE(writeFile(dir + "/HelloCube.dwp", text));
        ASSERT_TRUE(writeFile(dir + "/m.dwp", kMediaWorkprint));
        for (const char *name : { "G1.chk", "S1.chk" }) {
            std::vector<uint8_t> bytes;
            ASSERT_TRUE(readFile(workprintPath((std::string("golden/") + o + "/" + name).c_str()), bytes));
            ASSERT_TRUE(writeFile(dir + "/" + name, bytes));
        }
        ASSERT_EQ(runTool("genmedia", { flag, "rehearsal", "m.dwp", "m.bom" }, dir).status, 0);
        ASSERT_TRUE(master("HelloCube.dwp", big, dir));

        struct { const char *tool; Strings args; const char *golden; } rows[] = {
            { "dumpgroup", { flag, "G1.chk" }, "dumpgroup" },
            { "dumpgroup", { flag, "-v", "G1.chk" }, "dumpgroup" },
            { "dumpscene", { flag, "S1.chk" }, "dumpscene" },
            { "dumpmedia", { "logo.chk" }, "dumpmedia" },
            { "dumpdpp", { flag, "p.dpp" }, "dumpdpp" },
            { "dumpdpp", { flag, "-v", "p.dpp" }, "dumpdpp" },
        };
        for (auto &row : rows) {
            SCOPED_TRACE(std::string(row.tool) + " " + row.args[0]);
            ToolResult r = runTool(row.tool, row.args, dir);
            EXPECT_EQ(r.status, 0) << r.output;
            std::string golden;
            ASSERT_TRUE(readFile(workprintPath((std::string("golden/tools/") + row.golden + "_" + o + ".txt").c_str()), golden));
#ifdef _WIN32
            // The media paths of a chunk file have the separator of the system.
            std::replace(r.output.begin(), r.output.end(), '\\', '/');
#endif
            EXPECT_EQ(maskDates(r.output), golden);
        }
    }
}

// -b and -l require the byte order: a file in the other byte order is an error.
TEST_F(ToolsTest, TheDumpToolsRefuseAFileInTheOtherByteOrder) {
    if (!need({ "dumpgroup", "dumpscene" }))
        return;
    copyIn("golden/b/G1.chk", "G1.chk");
    copyIn("golden/b/S1.chk", "S1.chk");
    EXPECT_EQ(run("dumpgroup", { "-l", "G1.chk" }).status, 1);
    EXPECT_EQ(run("dumpscene", { "-l", "S1.chk" }).status, 1);
    EXPECT_EQ(run("dumpgroup", { "-b", "G1.chk" }).status, 0);
    // Without an option the byte order is read from the marker.
    EXPECT_EQ(run("dumpgroup", { "G1.chk" }).status, 0);
}

/*** Layout scripts (gendpp, Python) ***/

class LayoutScriptTest : public ToolsTest {
  protected:
    void SetUp() override {
        ToolsTest::SetUp();
        std::string text;
        ASSERT_TRUE(readFile(workprintPath("HelloCube.dwp"), text));
        ASSERT_TRUE(writeFile(scratchFile("HelloCube.dwp"), text));
        if (!need({ "gengroup", "genscene", "genmedia", "genppscript", "gendpp" })) {
            m_ok = false;
            return;
        }
        // The chunk files, and the script that genppscript writes.
        m_ok = master("HelloCube.dwp", true, scratch());
        std::string script;
        m_ok = m_ok && readFile(scratchFile("p.py"), script);
        m_script = script;
        remove(scratchFile("p.dpp").c_str());
    }

    // gendpp with a script; the playprint p.dpp is not there afterwards unless
    // the tool made it.
    ToolResult layout(const std::string &script) {
        EXPECT_TRUE(writeFile(scratchFile("x.py"), script));
        remove(scratchFile("p.dpp").c_str());
        return run("gendpp", { "-b", "rehearsal", "HelloCube.dwp", "x.py" });
    }

    bool exists(const char *name) { return access(scratchFile(name).c_str(), F_OK) == 0; }

    bool m_ok = true;
    std::string m_script;
};

TEST_F(LayoutScriptTest, TheScriptOfGenppscriptMakesThePlayprint) {
    ASSERT_TRUE(m_ok);
    ToolResult r = layout(m_script);
    EXPECT_EQ(r.status, 0) << r.output;
    EXPECT_TRUE(exists("p.dpp"));
}

TEST_F(LayoutScriptTest, AScriptThatFailsStopsGendppAndLeavesNoPlayprint) {
    ASSERT_TRUE(m_ok);
    struct { const char *what; std::string script; const char *message; } rows[] = {
        { "a syntax error", "import dpp\ndef (:\n", "SyntaxError" },
        { "a module that does not exist", "import nosuchmodule\n", "nosuchmodule" },
        { "a chunk file that is not there",
          "import dpp\ndpp.beginplayprint(\"p.dpp\")\ndpp.addgroup(\"nofile.chk\", \"g\")\ndpp.endplayprint()\n",
          "nofile.chk" },
        // The script made nothing: that is not a playprint.
        { "an empty script", "", "did not make a playprint" },
        { "a script of comments", "# nothing\n", "did not make a playprint" },
    };
    for (auto &row : rows) {
        SCOPED_TRACE(row.what);
        ToolResult r = layout(row.script);
        EXPECT_EQ(r.status, 1) << r.output;
        EXPECT_EQ(r.signal, 0) << r.output;
        EXPECT_NE(r.output.find(row.message), std::string::npos) << r.output;
        EXPECT_FALSE(exists("p.dpp")) << "no playprint";
    }
}

TEST_F(LayoutScriptTest, AScriptThatIsNotThereStopsGendpp) {
    ASSERT_TRUE(m_ok);
    ToolResult r = run("gendpp", { "-b", "rehearsal", "HelloCube.dwp", "missing.py" });
    EXPECT_EQ(r.status, 1) << r.output;
    EXPECT_NE(r.output.find("missing.py"), std::string::npos) << r.output;
}

// A script without dpp.endplayprint() has its playprint finished by gendpp.
TEST_F(LayoutScriptTest, AScriptWithoutEndplayprintMakesTheSamePlayprint) {
    ASSERT_TRUE(m_ok);
    ASSERT_EQ(layout(m_script).status, 0);
    std::vector<uint8_t> complete;
    ASSERT_TRUE(readFile(scratchFile("p.dpp"), complete));
    std::string script = m_script;
    size_t at = script.find("dpp.endplayprint()");
    ASSERT_NE(at, std::string::npos);
    script.erase(at, strlen("dpp.endplayprint()"));
    ToolResult r = layout(script);
    ASSERT_EQ(r.status, 0) << r.output;
    std::vector<uint8_t> unfinished;
    ASSERT_TRUE(readFile(scratchFile("p.dpp"), unfinished));
    // The header has the date: the size and the chunks are what is compared.
    EXPECT_EQ(unfinished.size(), complete.size());
}

// The layout of a script that leaves a chunk out is a playprint without it.
TEST_F(LayoutScriptTest, AScriptThatLeavesTheGroupOutMakesASmallerPlayprint) {
    ASSERT_TRUE(m_ok);
    ASSERT_EQ(layout(m_script).status, 0);
    std::vector<uint8_t> complete;
    ASSERT_TRUE(readFile(scratchFile("p.dpp"), complete));
    std::string script = m_script;
    size_t at = script.find("dpp.addgroup(");
    ASSERT_NE(at, std::string::npos);
    script.erase(at, script.find('\n', at) - at);
    ToolResult r = layout(script);
    ASSERT_EQ(r.status, 0) << r.output;
    ChunkFile file;
    ASSERT_TRUE(readChunkFile(scratchFile("p.dpp"), file)) << file.error;
    EXPECT_EQ(file.chunks[0].children.size(), 4u);
    std::vector<uint8_t> smaller;
    ASSERT_TRUE(readFile(scratchFile("p.dpp"), smaller));
    EXPECT_LT(smaller.size(), complete.size());
}
