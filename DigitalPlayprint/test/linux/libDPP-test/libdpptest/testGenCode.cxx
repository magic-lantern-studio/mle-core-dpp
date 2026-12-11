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

// Tests of the code generators of libDPPGen: gentables (MleDppGenCode, for
// C++ and for Java), genmakefile (MleDppGenMakefile) and genant (MleDppGenAnt).
// Their output is compared with the golden files in workprints/golden/gen, with
// the line of the date masked, and the generated headers and classes are
// compiled. The tools that write to a directory are also tried with a
// directory that does not exist, one that cannot be written, and a template
// that is not found.

#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <string>
#include <vector>

#include "libdpptest.h"

using namespace dpptest;

namespace {

// The workprint of the golden chunk files (see testDppItems.cxx).
const char *kWorkprint = "Items.dwp";

// The date is the only line of a generated file that differs between runs.
std::string maskDate(const std::string &text)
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

bool exists(const std::string &path) { return access(path.c_str(), F_OK) == 0; }

} // anonymous namespace

// GTEST_SKIP returns from the function that it is in, so it skips the test
// only in the body of the test: a macro, not a function that the test calls.
#define NEED_TOOL(tool) \
    do { \
        if (toolPath(tool).empty()) \
            GTEST_SKIP() << (tool) << " is not installed"; \
    } while (0)

class GenCodeTest : public ScratchFixture {
  protected:
    void SetUp() override {
        ScratchFixture::SetUp();
        std::string text;
        ASSERT_TRUE(readFile(workprintPath("golden/Items.dwp"), text));
        ASSERT_TRUE(writeFile(scratchFile(kWorkprint), text));
    }

    // Runs a tool of the title in the scratch directory.
    ToolResult run(const char *tool, const std::vector<std::string> &args) {
        return runTool(tool, args, scratch());
    }

    // The generated file is the golden file, but for the date.
    void expectGolden(const char *name) {
        SCOPED_TRACE(name);
        std::string made, golden;
        ASSERT_TRUE(readFile(scratchFile(name), made));
        ASSERT_TRUE(readFile(workprintPath((std::string("golden/gen/") + name).c_str()), golden));
        EXPECT_EQ(maskDate(made), golden);
        EXPECT_NE(made.find("Date: "), std::string::npos) << "the file has a date";
    }
};

/*** gentables ***/

TEST_F(GenCodeTest, GentablesWritesTheTablesInCpp) {
    NEED_TOOL("gentables");
    ToolResult r = run("gentables", { "rehearsal", kWorkprint });
    ASSERT_EQ(r.status, 0) << r.output;
    expectGolden("mltables.cxx");
}

TEST_F(GenCodeTest, GentablesWritesTheTablesInJava) {
    NEED_TOOL("gentables");
    ToolResult r = run("gentables", { "-j", "com.ex", "rehearsal", kWorkprint });
    ASSERT_EQ(r.status, 0) << r.output;
    expectGolden("MleRuntimeTables.java");
    EXPECT_FALSE(exists(scratchFile("mltables.cxx")));
}

TEST_F(GenCodeTest, GentablesWritesToTheDirectoryOfTheOption) {
    NEED_TOOL("gentables");
    ASSERT_EQ(mkdir(scratchFile("out").c_str(), 0755), 0);
    ToolResult r = run("gentables", { "-d", "out", "rehearsal", kWorkprint });
    ASSERT_EQ(r.status, 0) << r.output;
    EXPECT_TRUE(exists(scratchFile("out/mltables.cxx")));
    EXPECT_FALSE(exists(scratchFile("mltables.cxx")));
}

TEST_F(GenCodeTest, GentablesFailsWithADirectoryThatDoesNotExist) {
    NEED_TOOL("gentables");
    ToolResult r = run("gentables", { "-d", "no-such-dir", "rehearsal", kWorkprint });
    EXPECT_EQ(r.status, 1) << r.output;
    EXPECT_NE(r.output.find("mltables.cxx"), std::string::npos) << r.output;
    EXPECT_FALSE(exists(scratchFile("no-such-dir")));
}

TEST_F(GenCodeTest, GentablesFailsWithADirectoryThatCannotBeWritten) {
    NEED_TOOL("gentables");
    if (geteuid() == 0)
        GTEST_SKIP() << "root can write to any directory";
    ASSERT_EQ(mkdir(scratchFile("ro").c_str(), 0555), 0);
    ToolResult r = run("gentables", { "-d", "ro", "rehearsal", kWorkprint });
    chmod(scratchFile("ro").c_str(), 0755);
    EXPECT_EQ(r.status, 1) << r.output;
    EXPECT_FALSE(exists(scratchFile("ro/mltables.cxx")));
}

TEST_F(GenCodeTest, GentablesFailsWithATemplateThatIsNotFound) {
    NEED_TOOL("gentables");
    if (access("/usr/bin/env", X_OK) != 0)
        GTEST_SKIP() << "env is not installed";
    struct { std::vector<std::string> args; const char *tmpl; const char *file; } rows[] = {
        { { "rehearsal", kWorkprint }, "TitleCppCode.tmpl", "mltables.cxx" },
        { { "-j", "com.ex", "rehearsal", kWorkprint }, "TitleJavaCode.tmpl", "MleRuntimeTables.java" },
    };
    for (auto &row : rows) {
        SCOPED_TRACE(row.tmpl);
        std::vector<std::string> args = { "MLE_ROOT=" + scratchFile("no-such-root"), toolPath("gentables") };
        args.insert(args.end(), row.args.begin(), row.args.end());
        ToolResult r = runTool("/usr/bin/env", args, scratch());
        EXPECT_EQ(r.status, 1) << r.output;
        EXPECT_NE(r.output.find(row.tmpl), std::string::npos) << r.output;
        EXPECT_FALSE(exists(scratchFile(row.file))) << "nothing is written";
    }
}

TEST_F(GenCodeTest, GentablesChecksItsArguments) {
    NEED_TOOL("gentables");
    ToolResult none = run("gentables", {});
    EXPECT_EQ(none.status, 1);
    EXPECT_NE(none.output.find("Syntax:"), std::string::npos) << none.output;
    // Java needs a package, a workprint needs tags, and an option has to exist.
    EXPECT_EQ(run("gentables", { "-j" }).status, 1);
    EXPECT_EQ(run("gentables", { "rehearsal" }).status, 1);
    EXPECT_EQ(run("gentables", { "-x", "rehearsal", kWorkprint }).status, 1);
    EXPECT_EQ(run("gentables", { "rehearsal", kWorkprint, "extra" }).status, 1);
    ToolResult missing = run("gentables", { "rehearsal", "no-such.dwp" });
    EXPECT_NE(missing.status, 0) << missing.output;
    EXPECT_FALSE(exists(scratchFile("mltables.cxx")));
}

/*** The tools that write ids and tables fail in a directory that does not exist ***/

TEST_F(GenCodeTest, TheToolsFailWithADirectoryThatDoesNotExist) {
    struct { const char *tool; std::vector<std::string> args; } rows[] = {
        { "gengroup", { "-b", "-d", "nodir", "rehearsal", kWorkprint, "a.h", "g.h" } },
        { "genscene", { "-b", "-d", "nodir", "rehearsal", kWorkprint, "s.h" } },
        { "genmedia", { "-b", "-d", "nodir", "rehearsal", kWorkprint, "m.bom" } },
        { "genppscript", { "-d", "nodir", "rehearsal", kWorkprint, "p.dpp", "p.py", "toc" } },
    };
    for (auto &row : rows) {
        SCOPED_TRACE(row.tool);
        if (toolPath(row.tool).empty())
            continue;
        ToolResult r = run(row.tool, row.args);
        EXPECT_EQ(r.status, 1) << r.output;
        EXPECT_FALSE(exists(scratchFile("nodir")));
    }
}

/*** The generated headers and classes compile ***/

TEST_F(GenCodeTest, TheCppIdHeadersAreGoldenAndCompile) {
    NEED_TOOL("gengroup");
    NEED_TOOL("genscene");
    ASSERT_EQ(run("gengroup", { "-b", "rehearsal", kWorkprint, "a.h", "g.h" }).status, 0);
    ASSERT_EQ(run("genscene", { "-b", "rehearsal", kWorkprint, "s.h" }).status, 0);
    for (const char *name : { "a.h", "g.h", "s.h" }) {
        expectGolden(name);
        if (access("/usr/bin/g++", X_OK) == 0) {
            ToolResult cc = runTool("/usr/bin/g++", { "-fsyntax-only", "-x", "c++", name }, scratch());
            EXPECT_EQ(cc.status, 0) << name << ": " << cc.output;
        }
    }
}

TEST_F(GenCodeTest, TheJavaIdClassesAreGoldenAndCompile) {
    NEED_TOOL("gengroup");
    NEED_TOOL("genscene");
    ASSERT_EQ(run("gengroup", { "-b", "-j", "com.ex", "rehearsal", kWorkprint, "ActorID.java", "GroupID.java" }).status, 0);
    ASSERT_EQ(run("genscene", { "-b", "-j", "com.ex", "rehearsal", kWorkprint, "SceneID.java" }).status, 0);
    for (const char *name : { "ActorID.java", "GroupID.java", "SceneID.java" })
        expectGolden(name);
    std::string javac = "/usr/bin/javac";
    if (access(javac.c_str(), X_OK) != 0)
        GTEST_SKIP() << "javac is not installed";
    ToolResult cc = runTool(javac, { "-d", "classes", "ActorID.java", "GroupID.java", "SceneID.java" }, scratch(), 120);
    EXPECT_EQ(cc.status, 0) << cc.output;
    EXPECT_TRUE(exists(scratchFile("classes/com/ex/ActorID.class")));
}

/*** genmakefile and genant ***/

TEST_F(GenCodeTest, GenmakefileWritesTheGoldenMakefile) {
    NEED_TOOL("genmakefile");
    ToolResult r = run("genmakefile", { kWorkprint });
    ASSERT_EQ(r.status, 0) << r.output;
    expectGolden("Makefile.target");
}

TEST_F(GenCodeTest, GenantWritesTheGoldenBuildFile) {
    NEED_TOOL("genant");
    ToolResult r = run("genant", { kWorkprint });
    ASSERT_EQ(r.status, 0) << r.output;
    expectGolden("build.target.xml");
}

TEST_F(GenCodeTest, GenmakefileAndGenantFailInADirectoryThatCannotBeWritten) {
    if (geteuid() == 0)
        GTEST_SKIP() << "root can write to any directory";
    struct { const char *tool; const char *file; } rows[] = {
        { "genmakefile", "Makefile.target" }, { "genant", "build.target.xml" } };
    ASSERT_EQ(mkdir(scratchFile("ro").c_str(), 0555), 0);
    for (auto &row : rows) {
        SCOPED_TRACE(row.tool);
        if (toolPath(row.tool).empty())
            continue;
        ToolResult r = runTool(row.tool, { "../" + std::string(kWorkprint) }, scratchFile("ro"));
        EXPECT_NE(r.status, 0) << r.output;
        EXPECT_EQ(r.signal, 0) << r.output;
        EXPECT_FALSE(exists(scratchFile(std::string("ro/") + row.file)));
    }
    chmod(scratchFile("ro").c_str(), 0755);
}

// The templates the tools read are in $MLE_ROOT/lib64 (see mlConfig.h): the
// build installs all six, so that the generators find them.
TEST_F(GenCodeTest, TheBuildInstallsTheTemplates) {
    const char *root = getenv("MLE_ROOT");
    if (root == NULL)
        GTEST_SKIP() << "MLE_ROOT is not set";
    for (const char *name : { "TitleCppCode.tmpl", "TitleJavaCode.tmpl", "TitleMakefile.tmpl",
                              "TitleAnt.tmpl", "TOCCppGlobals.tmpl", "TOCJavaGlobals.tmpl" })
        EXPECT_TRUE(exists(std::string(root) + "/lib64/" + name)) << name;
}
