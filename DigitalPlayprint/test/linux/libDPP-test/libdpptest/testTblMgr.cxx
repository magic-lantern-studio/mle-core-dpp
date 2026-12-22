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

// Tests of MleDppTblMgr, the tables of the runtime: the classes, properties,
// Sets, Groups, Scenes and MediaRefs of a workprint, in the order that the
// runtime indexes them. Workprints are read from text, so each test says what
// is in it.

#include <filesystem>
#include <string.h>
#include <unistd.h>
#include <string>
#include <vector>

#include "libdpptest.h"

#include <mle/DppTblMgr.h>
#include <mle/DwpInput.h>
#include <mle/DwpItem.h>
#include <mle/mlErrno.h>

using namespace dpptest;

namespace {

// Two Actor classes, written in the reverse of the alphabetic order, with
// properties in the reverse order too; two Role classes; two Set classes and
// three Sets; Groups of two classes; a Scene; two MediaRef classes.
const char *kWorkprint =
    "#DWP 1.0 ascii\n"
    "( ActorDef Zebra ( HeaderFile z.h ) ( Package pz )\n"
    "  ( PropertyDef p2 int ) ( PropertyDef p1 float )\n"
    "  ( PropertyDef pic MediaRef ( MediaRefClass data MleVideoMediaRef ) ) )\n"
    "( ActorDef Alpha ( HeaderFile a.h ) ( PropertyDef q int ) )\n"
    "( RoleDef R2 ( HeaderFile r2.h ) )\n"
    "( RoleDef R1 ( HeaderFile r1.h ) )\n"
    "( SetDef Mid ( HeaderFile mid.h ) ( PropertyDef pos MlVector2 ) )\n"
    "( SetDef Aaa ( HeaderFile aaa.h ) ( PropertyDef size MlVector2 ) )\n"
    "( Stage St QtStage\n"
    "  ( Set SetB Mid ( Property pos MlVector2 1 2 ) )\n"
    "  ( Set SetA Aaa ( Property size MlVector2 3 4 ) )\n"
    "  ( Set SetC Mid ( Property pos MlVector2 5 6 ) ) )\n"
    "( Scene S1 MleScene ( HeaderFile s.h )\n"
    "  ( Group G2 MleGroup ( HeaderFile g.h )\n"
    "    ( Actor z1 Zebra ( Property p2 int 1 ) ( Property p1 float 2 ) )\n"
    "    ( Actor z2 Zebra ( Property p2 int 3 ) )\n"
    "    ( Actor a1 Alpha ( Property q int 4 ) ( RoleBinding R2 SetB ) ) )\n"
    "  ( Group G1 OtherGroup ( HeaderFile o.h )\n"
    "    ( Actor a2 Alpha ( Property q int 5 ) ( RoleBinding R1 SetA ) ) ) )\n"
    "( MediaRef m1 MleImageMediaRef ( HeaderFile img.h )\n"
    "  ( MediaRefSource ( Media 0 n media/n.png ) ) ( MediaRefTarget 0 ( Media 0 n media/n.png ) ) )\n"
    "( MediaRef m2 MleAudioMediaRef\n"
    "  ( MediaRefSource ( Media 0 a media/a.wav ) ) ( MediaRefTarget 0 ( Media 0 a media/a.wav ) ) )\n";

} // anonymous namespace

class TblMgrTest : public ScratchFixture {
  protected:
    void SetUp() override {
        ScratchFixture::SetUp();
        ASSERT_TRUE(initDPPTest());
    }

    void TearDown() override {
        delete m_tables;
        delete m_root;
        delete m_in;
        ScratchFixture::TearDown();
    }

    // Read the workprint and build the tables, for the tags (NULL for none).
    void build(const std::string &text, const char *tags = NULL, bool expectOk = true) {
        std::string path = scratchFile("t.dwp");
        ASSERT_TRUE(writeFile(path, text));
        delete m_tables;
        delete m_root;
        m_root = NULL;
        delete m_in;
        m_in = new MleDwpInput;
        ASSERT_EQ(m_in->openFile(path.c_str()), 0);
        m_root = MleDwpItem::readAll(m_in);
        ASSERT_EQ(m_in->getErrorCount(), 0);
        m_tables = new MleDppTblMgr;
        if (tags != NULL) {
            std::string copy(tags);
            ASSERT_TRUE(m_tables->setDiscriminators(m_root, &copy[0]));
        }
        // The tables are built, and usable, for a workprint that has errors too.
        m_ok = m_tables->buildIndexTables(m_root);
        if (expectOk)
            ASSERT_TRUE(m_ok);
    }

    bool m_ok = true;

    MleDwpInput *m_in = NULL;
    MleDwpItem *m_root = NULL;
    MleDppTblMgr *m_tables = NULL;
};

TEST_F(TblMgrTest, ActorClassesAndPropertiesAreInAlphabeticOrder) {
    build(kWorkprint);
    ASSERT_EQ(m_tables->getActorClassTableSize(), 2);
    EXPECT_EQ(m_tables->actorClassRuntimeName("Alpha"), 0);
    EXPECT_EQ(m_tables->actorClassRuntimeName("Zebra"), 1);

    TblMgrItems *classes = m_tables->getActorClassTable();
    ActorClassTableItem *alpha = (ActorClassTableItem *)classes->items[0];
    ActorClassTableItem *zebra = (ActorClassTableItem *)classes->items[1];
    EXPECT_STREQ(alpha->name, "Alpha");
    EXPECT_EQ(alpha->numProperties, 1);
    EXPECT_STREQ(alpha->headerFile, "a.h");
    EXPECT_EQ(alpha->package, nullptr);
    EXPECT_STREQ(zebra->name, "Zebra");
    EXPECT_EQ(zebra->numProperties, 2) << "a property of an Actor counts once, however many Actors use it";
    EXPECT_STREQ(zebra->headerFile, "z.h");
    EXPECT_STREQ(zebra->package, "pz");

    // The properties are "Class_name", in alphabetic order.
    ASSERT_EQ(m_tables->getActorPropTableSize(), 3);
    EXPECT_EQ(m_tables->actorPropRuntimeName("Alpha", "q"), 0);
    EXPECT_EQ(m_tables->actorPropRuntimeName("Zebra", "p1"), 1);
    EXPECT_EQ(m_tables->actorPropRuntimeName("Zebra", "p2"), 2);
}

TEST_F(TblMgrTest, RoleClassesAreInAlphabeticOrder) {
    build(kWorkprint);
    ASSERT_EQ(m_tables->getRoleClassTableSize(), 2);
    EXPECT_EQ(m_tables->roleClassRuntimeName("R1"), 0);
    EXPECT_EQ(m_tables->roleClassRuntimeName("R2"), 1);
    RoleClassTableItem *r1 = (RoleClassTableItem *)m_tables->getRoleClassTable()->items[0];
    EXPECT_STREQ(r1->headerFile, "r1.h");
}

// The Sets are in the order of the workprint, as the order is important; the
// Set classes are in alphabetic order.
TEST_F(TblMgrTest, SetsAreInTheOrderOfTheWorkprintAndSetClassesAreAlphabetic) {
    build(kWorkprint);
    ASSERT_EQ(m_tables->getSetTableSize(), 3);
    EXPECT_EQ(m_tables->setRuntimeName("SetB"), 0);
    EXPECT_EQ(m_tables->setRuntimeName("SetA"), 1);
    EXPECT_EQ(m_tables->setRuntimeName("SetC"), 2);
    SetTableItem *first = (SetTableItem *)m_tables->getSetTable()->items[0];
    EXPECT_STREQ(first->type, "Mid");

    ASSERT_EQ(m_tables->getSetClassTableSize(), 2);
    EXPECT_EQ(m_tables->setClassRuntimeName("Aaa"), 0);
    EXPECT_EQ(m_tables->setClassRuntimeName("Mid"), 1);
    SetClassTableItem *aaa = (SetClassTableItem *)m_tables->getSetClassTable()->items[0];
    EXPECT_EQ(aaa->numProperties, 1);
    EXPECT_STREQ(aaa->headerFile, "aaa.h");

    ASSERT_EQ(m_tables->getSetPropTableSize(), 2);
    EXPECT_EQ(m_tables->setPropRuntimeName("Aaa", "size"), 0);
    EXPECT_EQ(m_tables->setPropRuntimeName("Mid", "pos"), 1);
}

TEST_F(TblMgrTest, GroupClassesAreAlphabeticAndGroupInstancesAreInWorkprintOrder) {
    build(kWorkprint);
    ASSERT_EQ(m_tables->getGroupClassTableSize(), 2);
    EXPECT_EQ(m_tables->groupClassRuntimeName("MleGroup"), 0);
    EXPECT_EQ(m_tables->groupClassRuntimeName("OtherGroup"), 1);
    ASSERT_EQ(m_tables->getGroupInstanceTableSize(), 2);
    EXPECT_EQ(m_tables->groupInstanceRuntimeName("G2"), 0);
    EXPECT_EQ(m_tables->groupInstanceRuntimeName("G1"), 1);
    ASSERT_EQ(m_tables->getSceneClassTableSize(), 1);
    EXPECT_EQ(m_tables->sceneClassRuntimeName("MleScene"), 0);
    SceneClassTableItem *scene = (SceneClassTableItem *)m_tables->getSceneClassTable()->items[0];
    EXPECT_STREQ(scene->headerFile, "s.h");
}

TEST_F(TblMgrTest, MediaRefClassesAreAlphabetic) {
    build(kWorkprint);
    ASSERT_EQ(m_tables->getMediaRefTableSize(), 2);
    EXPECT_EQ(m_tables->mediarefClassRuntimeName("MleAudioMediaRef"), 0);
    EXPECT_EQ(m_tables->mediarefClassRuntimeName("MleImageMediaRef"), 1);
}

TEST_F(TblMgrTest, AnUnknownNameIsNotInTheTableAndSetsTheError) {
    build(kWorkprint);
    struct { const char *what; int index; } rows[] = {
        { "actor class", m_tables->actorClassRuntimeName("Nothing") },
        { "actor property", m_tables->actorPropRuntimeName("Alpha", "nothing") },
        { "actor property of another class", m_tables->actorPropRuntimeName("Alpha", "p1") },
        { "role class", m_tables->roleClassRuntimeName("Nothing") },
        { "set", m_tables->setRuntimeName("Nothing") },
        { "set class", m_tables->setClassRuntimeName("Nothing") },
        { "set property", m_tables->setPropRuntimeName("Mid", "size") },
        { "group class", m_tables->groupClassRuntimeName("Nothing") },
        { "group instance", m_tables->groupInstanceRuntimeName("Nothing") },
        { "scene class", m_tables->sceneClassRuntimeName("Nothing") },
        { "mediaref class", m_tables->mediarefClassRuntimeName("Nothing") },
    };
    for (auto &row : rows)
        EXPECT_EQ(row.index, MLE_DPP_BADTBL_INDEX) << row.what;

    mlSetErrno(0);
    EXPECT_EQ(m_tables->setRuntimeName("Nothing"), MLE_DPP_BADTBL_INDEX);
    EXPECT_EQ(mlGetErrno(), MLE_E_MASTERLIB_BADTBLINDEX);
}

TEST_F(TblMgrTest, AWorkprintWithNothingInItHasEmptyTables) {
    build("#DWP 1.0 ascii\n");
    EXPECT_EQ(m_tables->getActorClassTableSize(), 0);
    EXPECT_EQ(m_tables->getRoleClassTableSize(), 0);
    EXPECT_EQ(m_tables->getSetClassTableSize(), 0);
    EXPECT_EQ(m_tables->getActorPropTableSize(), 0);
    EXPECT_EQ(m_tables->getSetPropTableSize(), 0);
    EXPECT_EQ(m_tables->getSetTableSize(), 0);
    EXPECT_EQ(m_tables->getGroupClassTableSize(), 0);
    EXPECT_EQ(m_tables->getGroupInstanceTableSize(), 0);
    EXPECT_EQ(m_tables->getSceneClassTableSize(), 0);
    EXPECT_EQ(m_tables->getMediaRefTableSize(), 0);
    EXPECT_EQ(m_tables->actorClassRuntimeName("Alpha"), MLE_DPP_BADTBL_INDEX);
}

// A table that is built is not changed by a second call on the same root:
// duplicates do not make a second entry.
TEST_F(TblMgrTest, TwoActorsOfOneClassAreOneClass) {
    build("#DWP 1.0 ascii\n"
          "( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
          "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
          "  ( Actor x A ( Property p int 1 ) ) ( Actor y A ( Property p int 2 ) )\n"
          "  ( Actor z A ( Property p int 3 ) ) ) )\n");
    EXPECT_EQ(m_tables->getActorClassTableSize(), 1);
    EXPECT_EQ(m_tables->getActorPropTableSize(), 1);
    EXPECT_EQ(((ActorClassTableItem *)m_tables->getActorClassTable()->items[0])->numProperties, 1);
}

// Tags: an item that has a tag is in the tables only for a build with it.
TEST_F(TblMgrTest, TagsSelectWhatIsInTheTables) {
    const std::string text =
        "#DWP 1.0 ascii\n"
        "( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
        "( ActorDef B ( HeaderFile b.h ) ( PropertyDef p int ) )\n"
        "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
        "  ( Actor x A ( Property p int 1 ) )\n"
        "  ( Actor +debug y B ( Property p int 2 ) ) ) )\n";
    build(text, "release");
    EXPECT_EQ(m_tables->getActorClassTableSize(), 1) << "the tagged Actor is not in a build without its tag";
    EXPECT_EQ(m_tables->actorClassRuntimeName("A"), 0);
    EXPECT_EQ(m_tables->actorClassRuntimeName("B"), MLE_DPP_BADTBL_INDEX);

    build(text, "debug");
    EXPECT_EQ(m_tables->getActorClassTableSize(), 2);
    EXPECT_EQ(m_tables->actorClassRuntimeName("B"), 1);

    build(text, "debug:release");
    EXPECT_EQ(m_tables->getActorClassTableSize(), 2) << "tags are separated by colons";
}

/*** Workprints that are not complete ***/

// Classes are sorted and made unique only if the workprint has properties; a
// workprint where no Actor has a property must still have its classes in
// alphabetic order.
TEST_F(TblMgrTest, ActorClassesAreAlphabeticWhenNoActorHasAProperty) {
    build("#DWP 1.0 ascii\n"
          "( ActorDef Zebra ( HeaderFile z.h ) )\n"
          "( ActorDef Alpha ( HeaderFile a.h ) )\n"
          "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
          "  ( Actor z Zebra ) ( Actor a Alpha ) ) )\n");
    ASSERT_EQ(m_tables->getActorClassTableSize(), 2);
    EXPECT_EQ(m_tables->actorClassRuntimeName("Alpha"), 0);
    EXPECT_EQ(m_tables->actorClassRuntimeName("Zebra"), 1);
}

TEST_F(TblMgrTest, SetClassesAreAlphabeticWhenNoSetHasAProperty) {
    build("#DWP 1.0 ascii\n"
          "( SetDef Zed ( HeaderFile z.h ) )\n"
          "( SetDef Abc ( HeaderFile a.h ) )\n"
          "( Stage St QtStage ( Set S1 Zed ) ( Set S2 Abc ) )\n");
    ASSERT_EQ(m_tables->getSetClassTableSize(), 2);
    EXPECT_EQ(m_tables->setClassRuntimeName("Abc"), 0);
    EXPECT_EQ(m_tables->setClassRuntimeName("Zed"), 1);
}

// A Role that is bound but has no RoleDef is an error, and makes no class. (It
// used to leave an entry with no data, that stopped a Debug build.)
TEST_F(TblMgrTest, ARoleWithNoRoleDefIsNotInTheTable) {
    ::testing::internal::CaptureStderr();
    build("#DWP 1.0 ascii\n"
          "( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
          "( SetDef Mid ( HeaderFile m.h ) )\n"
          "( Stage St QtStage ( Set S1 Mid ) )\n"
          "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
          "  ( Actor x A ( Property p int 1 ) ( RoleBinding NoDef S1 ) ) ) )\n",
          NULL, false);
    ::testing::internal::GetCapturedStderr();
    EXPECT_FALSE(m_ok);
    EXPECT_EQ(m_tables->getRoleClassTableSize(), 0)
        << "there is no entry for a Role that has no RoleDef";
    EXPECT_EQ(m_tables->roleClassRuntimeName("NoDef"), MLE_DPP_BADTBL_INDEX);
}

// The NULL binding makes no Role class.
TEST_F(TblMgrTest, TheNullRoleBindingMakesNoRoleClass) {
    build("#DWP 1.0 ascii\n"
          "( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
          "( RoleDef NULL ( HeaderFile n.h ) )\n"
          "( SetDef Mid ( HeaderFile m.h ) )\n"
          "( Stage St QtStage ( Set S1 Mid ) )\n"
          "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
          "  ( Actor x A ( Property p int 1 ) ( RoleBinding NULL S1 ) ) ) )\n");
    EXPECT_EQ(m_tables->getRoleClassTableSize(), 0);
}

// An Actor class that has no ActorDef is an error that names the class; the
// tables are still built, with no header file.
TEST_F(TblMgrTest, AnActorWithNoActorDefIsAnErrorThatNamesTheActorClass) {
    ::testing::internal::CaptureStderr();
    build("#DWP 1.0 ascii\n"
          "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
          "  ( Actor x Nameless ( Property p int 1 ) ) ) )\n", NULL, false);
    EXPECT_FALSE(m_ok);
    std::string warnings = ::testing::internal::GetCapturedStderr();
    EXPECT_EQ(m_tables->getActorClassTableSize(), 1);
    EXPECT_EQ(m_tables->actorClassRuntimeName("Nameless"), 0);
    EXPECT_EQ(((ActorClassTableItem *)m_tables->getActorClassTable()->items[0])->headerFile, nullptr);
    EXPECT_NE(warnings.find("Nameless"), std::string::npos)
        << "the warning names the class: " << warnings;
}

TEST_F(TblMgrTest, ASetWithNoSetDefIsAnErrorThatNamesTheSetClass) {
    ::testing::internal::CaptureStderr();
    build("#DWP 1.0 ascii\n"
          "( Stage St QtStage ( Set S1 Missing ( Property pos MlVector2 1 2 ) ) )\n", NULL, false);
    EXPECT_FALSE(m_ok);
    std::string warnings = ::testing::internal::GetCapturedStderr();
    EXPECT_EQ(m_tables->getSetClassTableSize(), 1);
    EXPECT_EQ(m_tables->setRuntimeName("S1"), 0);
    EXPECT_NE(warnings.find("Missing"), std::string::npos)
        << "the warning names the class: " << warnings;
}

// The same property with two types in one Actor class is reported.
TEST_F(TblMgrTest, APropertyUsedWithTwoTypesIsReported) {
    ::testing::internal::CaptureStderr();
    build("#DWP 1.0 ascii\n"
          "( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
          "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
          "  ( Actor x A ( Property p int 1 ) ) ( Actor y A ( Property p float 2 ) ) ) )\n",
          NULL, false);
    std::string warnings = ::testing::internal::GetCapturedStderr();
    EXPECT_FALSE(m_ok);
    EXPECT_NE(warnings.find("inconsistently"), std::string::npos) << warnings;
    EXPECT_NE(warnings.find("property p"), std::string::npos) << warnings;
}

// A Role that is bound to a Set that is not in the workprint is an error. (A
// Debug build stopped on an assertion, and a Release build bound Set 0.)
TEST_F(TblMgrTest, ARoleBoundToAnUnknownSetIsAnError) {
    ::testing::internal::CaptureStderr();
    build("#DWP 1.0 ascii\n"
          "( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
          "( RoleDef R ( HeaderFile r.h ) )\n"
          "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
          "  ( Actor x A ( Property p int 1 ) ( RoleBinding R NoSuchSet ) ) ) )\n", NULL, false);
    std::string errors = ::testing::internal::GetCapturedStderr();
    EXPECT_FALSE(m_ok);
    EXPECT_NE(errors.find("NoSuchSet"), std::string::npos) << errors;
    EXPECT_NE(errors.find("Role R"), std::string::npos) << errors;
    EXPECT_EQ(m_tables->setRuntimeName("NoSuchSet"), MLE_DPP_BADTBL_INDEX);
}

TEST_F(TblMgrTest, AGoodWorkprintHasNoErrors) {
    ::testing::internal::CaptureStderr();
    build(kWorkprint);
    EXPECT_EQ(::testing::internal::GetCapturedStderr(), "");
    EXPECT_TRUE(m_ok);
}

/*** Actor templates (found by the fuzzer: these were endless loops) ***/

// An ActorTemplate in a workprint made the builder of the tables loop for
// ever, as it looked for any template and not for the template of the class.
TEST_F(TblMgrTest, AnActorTemplateIsFollowedToItsClass) {
    ::testing::internal::CaptureStderr();
    build("#DWP 1.0 ascii\n"
          "( ActorDef Base ( HeaderFile b.h ) ( PropertyDef q int ) )\n"
          "( ActorTemplate Tmpl Base ( Property q int 3 ) )\n"
          "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
          "  ( Actor x Tmpl ( Property q int 1 ) ) ) )\n", NULL, false);
    ::testing::internal::GetCapturedStderr();
    EXPECT_GE(m_tables->getActorClassTableSize(), 1);
}

// Templates that name each other (or one that names itself) are not a chain.
TEST_F(TblMgrTest, ActorTemplatesThatNameEachOtherAreAnError) {
    for (const char *templates : { "( ActorTemplate A B ) ( ActorTemplate B A )",
                                   "( ActorTemplate A A )" }) {
        SCOPED_TRACE(templates);
        ::testing::internal::CaptureStderr();
        build(std::string("#DWP 1.0 ascii\n") + templates + "\n"
              "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
              "  ( Actor x A ( Property q int 1 ) ) ) )\n", NULL, false);
        std::string warnings = ::testing::internal::GetCapturedStderr();
        EXPECT_FALSE(m_ok);
        EXPECT_NE(warnings.find("name each other"), std::string::npos) << warnings;
    }
}

/*** The tools stop on a workprint that cannot be mastered ***/

namespace {

struct BadWorkprint {
    const char *name;
    const char *text;
    const char *message;   // what the error says
};

const BadWorkprint kBadWorkprints[] = {
    { "missing SetDef",
      "#DWP 1.0 ascii\n( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
      "( RoleDef R ( HeaderFile r.h ) )\n"
      "( Stage St QtStage ( Set S1 Missing ( Property pos MlVector2 1 2 ) ) )\n"
      "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
      "  ( Actor x A ( Property p int 1 ) ( RoleBinding R S1 ) ) ) )\n",
      "SetDef for Missing" },
    { "missing ActorDef",
      "#DWP 1.0 ascii\n( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
      "  ( Actor x Nameless ( Property p int 1 ) ) ) )\n",
      "ActorDef for Nameless" },
    { "missing RoleDef",
      "#DWP 1.0 ascii\n( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
      "( SetDef Mid ( HeaderFile m.h ) )\n( Stage St QtStage ( Set S1 Mid ) )\n"
      "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
      "  ( Actor x A ( Property p int 1 ) ( RoleBinding NoDef S1 ) ) ) )\n",
      "RoleDef for NoDef" },
    { "role bound to an unknown Set",
      "#DWP 1.0 ascii\n( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
      "( RoleDef R ( HeaderFile r.h ) )\n"
      "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
      "  ( Actor x A ( Property p int 1 ) ( RoleBinding R NoSuchSet ) ) ) )\n",
      "NoSuchSet" },
    { "GroupRef to a missing Group",
      "#DWP 1.0 ascii\n( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
      "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
      "  ( Actor x A ( Property p int 1 ) ) ) ( GroupRef Nowhere ) )\n",
      "GroupRef Nowhere" },
    { "property of two types",
      "#DWP 1.0 ascii\n( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
      "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
      "  ( Actor x A ( Property p int 1 ) ) ( Actor y A ( Property p float 2 ) ) ) )\n",
      "inconsistently" },
};

} // anonymous namespace

class BadWorkprintTest : public ScratchFixture {};

// Each of these made the tools exit with 0 and write chunk files (and a Debug
// build stopped on an assertion for the Roles).
TEST_F(BadWorkprintTest, ToolsExitWithOneAndWriteNothing) {
    for (const char *tool : { "gengroup", "genscene", "gentables" })
        ASSERT_FALSE(toolPath(tool).empty()) << tool;
    for (const BadWorkprint &bad : kBadWorkprints) {
        SCOPED_TRACE(bad.name);
        std::string dir = scratchFile(std::string("d") + std::to_string(&bad - kBadWorkprints));
        ASSERT_TRUE(std::filesystem::create_directory(dir));
        ASSERT_TRUE(writeFile(dir + "/w.dwp", bad.text));
        struct { const char *tool; std::vector<std::string> args; } runs[] = {
            { "gengroup", { "-b", "none", "w.dwp", "a.h", "g.h" } },
            { "genscene", { "-b", "none", "w.dwp", "s.h" } },
            { "gentables", { "none", "w.dwp" } },
        };
        for (auto &run : runs) {
            ToolResult r = runTool(run.tool, run.args, dir);
            EXPECT_EQ(r.signal, 0) << run.tool << ": " << r.output;
            EXPECT_EQ(r.status, 1) << run.tool << ": " << r.output;
            EXPECT_NE(r.output.find(bad.message), std::string::npos) << run.tool << ": " << r.output;
        }
        // Nothing was written: only the workprint is in the directory.
        std::string listing;
        for (const auto &entry : std::filesystem::directory_iterator(dir))
            listing += entry.path().filename().string() + "\n";
        EXPECT_EQ(listing, "w.dwp\n") << "files were left behind";
    }
}

// A property that the ActorDef does not define is a warning, as before: the
// workprint is mastered.
TEST_F(BadWorkprintTest, APropertyThatTheActorDefDoesNotDefineIsStillMastered) {
    ASSERT_FALSE(toolPath("gengroup").empty());
    ASSERT_TRUE(writeFile(scratchFile("w.dwp"),
        "#DWP 1.0 ascii\n( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
        "( Scene S MleScene ( HeaderFile s.h ) ( Group G MleGroup ( HeaderFile g.h )\n"
        "  ( Actor x A ( Property notdefined int 1 ) ) ) )\n"));
    ToolResult r = runTool("gengroup", { "-b", "none", "w.dwp", "a.h", "g.h" }, scratch());
    EXPECT_EQ(r.status, 0) << r.output;
    EXPECT_EQ(access(scratchFile("G.chk").c_str(), F_OK), 0);
}
