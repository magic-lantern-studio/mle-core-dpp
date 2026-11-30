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
// Java title with the tools. No Java is compiled.

// Include system header files.
#include <unistd.h>
#include <string>
#include <vector>

// Include DPP test header files.
#include "libdpptest.h"

using namespace dpptest;

class GenAntTest : public ScratchFixture {};

// The tool runs with a MLE_ROOT that has no template (env sets it after
// runTool did).
TEST_F(GenAntTest, FailsWhenTheTemplateCannotBeRead) {
    std::string tool = toolPath("genant");
    if (tool.empty())
        GTEST_SKIP() << "genant is not installed";
    if (access("/usr/bin/env", X_OK) != 0)
        GTEST_SKIP() << "env is not installed";

    ToolResult result = runTool("/usr/bin/env",
        { "MLE_ROOT=" + scratchFile("no-such-root"), tool, workprintPath("HelloCube.dwp") },
        scratch());
    EXPECT_EQ(result.status, 1) << result.output;
    EXPECT_EQ(result.signal, 0);
    EXPECT_NE(result.output.find("TitleAnt.tmpl"), std::string::npos)
        << "the error names the template: " << result.output;
    EXPECT_NE(access(scratchFile("build.target.xml").c_str(), F_OK), 0)
        << "no build file is written";
}

TEST_F(GenAntTest, FailsWithoutAWorkprintOrWithOneThatCannotBeOpened) {
    if (toolPath("genant").empty())
        GTEST_SKIP() << "genant is not installed";
    ToolResult none = runTool("genant", {}, scratch());
    EXPECT_EQ(none.status, 1) << none.output;
    EXPECT_NE(none.output.find("Usage"), std::string::npos) << none.output;

    ToolResult missing = runTool("genant", { scratchFile("missing.dwp") }, scratch());
    EXPECT_EQ(missing.status, 1) << missing.output;
    EXPECT_EQ(missing.signal, 0) << missing.output;
    EXPECT_NE(access(scratchFile("build.target.xml").c_str(), F_OK), 0);
}

TEST_F(GenAntTest, WritesABuildFileThatListsTheActors) {
    if (toolPath("genant").empty())
        GTEST_SKIP() << "genant is not installed";
    ToolResult result = runTool("genant", { workprintPath("HelloCube.dwp") }, scratch());
    ASSERT_EQ(result.status, 0) << result.output;

    std::string xml;
    ASSERT_TRUE(readFile(scratchFile("build.target.xml"), xml));
    EXPECT_EQ(xml.compare(0, 5, "<?xml"), 0);
    EXPECT_NE(xml.find("File: build.target.xml"), std::string::npos);
    EXPECT_NE(xml.find("<echo message=\"CubeActor\"/>"), std::string::npos);
    EXPECT_NE(xml.find("-f build.target.xml"), std::string::npos) << "the usage names the file";
    EXPECT_NE(xml.find("${package}"), std::string::npos) << "the Ant properties are written";
    EXPECT_EQ(xml.find("\\$"), std::string::npos);
    EXPECT_EQ(xml.find("${DATE}"), std::string::npos);
    EXPECT_EQ(xml.find("${FILENAME}"), std::string::npos);
    EXPECT_EQ(xml.find("${NAME_STRING}"), std::string::npos);

    const std::string xmllint = "/usr/bin/xmllint";
    if (access(xmllint.c_str(), X_OK) == 0) {
        ToolResult lint = runTool(xmllint, { "--noout", "build.target.xml" }, scratch());
        EXPECT_EQ(lint.status, 0) << "the build file is not well formed: " << lint.output;
    }
}

// Ant runs the tools, with their -j options, and the Java sources and the
// playprint are made in the byte order that was asked for.
TEST_F(GenAntTest, BuildFileMastersAJavaTitleInEachByteOrder) {
    if (toolPath("genant").empty())
        GTEST_SKIP() << "genant is not installed";
    const std::string ant = "/usr/bin/ant";
    if (access(ant.c_str(), X_OK) != 0)
        GTEST_SKIP() << "Ant is not installed";
    for (const char *name : { "gentables", "gengroup", "genscene", "genmedia", "genppscript", "gendpp" })
        if (toolPath(name).empty())
            GTEST_SKIP() << name << " is not installed";

    std::string text;
    ASSERT_TRUE(readFile(workprintPath("HelloCube.dwp"), text));
    ASSERT_TRUE(writeFile(scratchFile("title.dwp"), text));
    ToolResult generated = runTool("genant", { "title.dwp" }, scratch());
    ASSERT_EQ(generated.status, 0) << generated.output;

    std::vector<std::string> common = { "-f", "build.target.xml", "-Dpackage=com.example.title",
        "-Dworkprint=title.dwp",
        "-Dgentables=" + toolPath("gentables"), "-Dgengroup=" + toolPath("gengroup"),
        "-Dgenscene=" + toolPath("genscene"), "-Dgenmedia=" + toolPath("genmedia"),
        "-Dgenppscript=" + toolPath("genppscript"), "-Dgendpp=" + toolPath("gendpp") };

    // Without a package the build stops, and no tool has run.
    {
        std::vector<std::string> args = common;
        args.erase(args.begin() + 2);
        ToolResult nopackage = runTool(ant, args, scratch(), 120);
        EXPECT_NE(nopackage.status, 0) << nopackage.output;
        EXPECT_NE(nopackage.output.find("Set the Java package"), std::string::npos) << nopackage.output;
        EXPECT_NE(access(scratchFile("gen").c_str(), F_OK), 0);
    }

    for (bool big : { true, false }) {
        SCOPED_TRACE(big ? "big endian" : "little endian");
        std::vector<std::string> args = common;
        args.push_back(std::string("-Dendian=") + (big ? "b" : "l"));
        ToolResult built = runTool(ant, args, scratch(), 120);
        ASSERT_EQ(built.status, 0) << built.output;

        std::vector<uint8_t> playprint, group;
        ASSERT_TRUE(readFile(scratchFile("out/playprint.dpp"), playprint));
        ASSERT_TRUE(readFile(scratchFile("gen/group1.chk"), group));
        ASSERT_GE(playprint.size(), 4u);
        ASSERT_GE(group.size(), 4u);
        EXPECT_EQ(std::string(playprint.begin(), playprint.begin() + 4), big ? "PPBE" : "ELPP");
        EXPECT_EQ(std::string(group.begin(), group.begin() + 4), big ? "MLBE" : "MLLE");

        // The Java classes that the tools fix the names of, in the package.
        for (const char *file : { "gen/MleRuntimeTables.java", "gen/ActorID.java", "gen/GroupID.java",
                                  "gen/SceneID.java", "out/DppTOC.java" }) {
            std::string source;
            ASSERT_TRUE(readFile(scratchFile(file), source)) << file;
            EXPECT_NE(source.find("package com.example.title;"), std::string::npos) << file;
        }

        // The Actors of the workprint are listed.
        std::vector<std::string> listArgs = args;
        listArgs.push_back("actors");
        ToolResult actors = runTool(ant, listArgs, scratch(), 120);
        EXPECT_NE(actors.output.find("CubeActor"), std::string::npos) << actors.output;

        std::vector<std::string> cleanArgs = args;
        cleanArgs.push_back("clean");
        ASSERT_EQ(runTool(ant, cleanArgs, scratch(), 120).status, 0);
        EXPECT_NE(access(scratchFile("gen").c_str(), F_OK), 0);
    }
}
