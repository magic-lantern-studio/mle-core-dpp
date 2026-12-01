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

// The items that the workprint reader makes in a playprint program (MleDppActor,
// MleDppGroup, ...): the class of each item, and what it writes to a Group
// chunk file. The indexes are not zero, so that a missing index shows.

#include <string.h>
#include <string>
#include <vector>

#include "libdpptest.h"

#include <mle/agopcode.h>
#include <mle/DppActor.h>
#include <mle/DppActorGroupOutput.h>
#include <mle/DppGroup.h>
#include <mle/DppGroupRef.h>
#include <mle/DppItem.h>
#include <mle/DppProperty.h>
#include <mle/DppRoleAttachment.h>
#include <mle/DppRoleBinding.h>
#include <mle/DppScene.h>
#include <mle/DppSet.h>
#include <mle/DwpFinder.h>
#include <mle/DwpInput.h>
#include <mle/DwpItem.h>

using namespace dpptest;

namespace {

// Actor classes A and B (indexes 0 and 1), Role classes R1 and R2, Set
// classes and Sets: SetA and SetB. a1 is a B with a property, a role and an
// attachment; b1 is a B with nothing. Scene S1 has the Group G1 and a
// reference to the Group G2 of Scene S2.
const char *kItems =
    "#DWP 1.0 ascii\n"
    "( ActorDef A ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
    "( ActorDef B ( HeaderFile b.h ) ( PropertyDef q int ) )\n"
    "( RoleDef R1 ( HeaderFile r1.h ) )\n"
    "( RoleDef R2 ( HeaderFile r2.h ) )\n"
    "( SetDef Mid ( HeaderFile mid.h ) )\n"
    "( Stage St QtStage ( Set SetA Mid ) ( Set SetB Mid ) )\n"
    "( Scene S1 MleScene ( HeaderFile s.h )\n"
    "  ( Group G1 MleGroup ( HeaderFile g.h )\n"
    "    ( Actor a1 B ( Property q int 7 ) ( RoleBinding R2 SetB ) ( RoleAttachment a1 b1 ) )\n"
    "    ( Actor b1 B ) )\n"
    "  ( GroupRef G2 ) )\n"
    "( Scene S2 MleScene ( HeaderFile s.h )\n"
    "  ( Group G2 MleGroup ( HeaderFile g.h ) ( Actor c1 A ( Property p int 1 ) ) ) )\n";

typedef std::vector<uint8_t> Bytes;

} // anonymous namespace

class DppItemsTest : public ScratchFixture {
  protected:
    void SetUp() override {
        ScratchFixture::SetUp();
        ASSERT_TRUE(initDPPTest());
        m_in = new MleDwpInput;
        ASSERT_TRUE(writeFile(scratchFile("items.dwp"), kItems));
        ASSERT_EQ(m_in->openFile(scratchFile("items.dwp").c_str()), 0);
        m_root = MleDwpItem::readAll(m_in);
        ASSERT_EQ(m_in->getErrorCount(), 0);
        MleDppActorGroupOutput::setOutputDirectory(scratch().c_str());
        m_out = new MleDppActorGroupOutput(m_root, FALSE, FALSE, 0, NULL);
        char tags[] = "rehearsal", actor[] = "a.h", group[] = "g.h";
        ASSERT_TRUE(m_out->init(tags, actor, group));
        ASSERT_EQ(m_out->openFile("t.chk"), 0);
    }

    void TearDown() override {
        delete m_out;
        delete m_root;
        MleDppActorGroupOutput::setOutputDirectory(NULL);
        delete m_in;
        ScratchFixture::TearDown();
    }

    // The item of a type with a name (any name if NULL); the number of
    // items of the type is in count.
    MleDwpItem *find(MleDwpType type, const char *name, int *count = NULL) {
        MleDwpFinder finder(type, name, 1);
        finder.find(m_root);
        if (count)
            *count = finder.getNumItems();
        return finder.getNumItems() > 0 ? finder.getItems()[0] : NULL;
    }

    // What the items wrote to the chunk file, after its header.
    Bytes finish() {
        EXPECT_EQ(m_out->closeFile(), 0);
        Bytes all;
        EXPECT_TRUE(readFile(scratchFile("t.chk"), all));
        EXPECT_GE(all.size(), (size_t)MLE_DPP_CHUNKFILE_HEADER_SIZE + 1);
        // Without the header and the end opcode.
        return Bytes(all.begin() + MLE_DPP_CHUNKFILE_HEADER_SIZE, all.end() - 1);
    }

    MleDwpInput *m_in = NULL;
    MleDwpItem *m_root = NULL;
    MleDppActorGroupOutput *m_out = NULL;
};

// The reader makes the playprint class of each item, so the item can write
// itself.
TEST_F(DppItemsTest, TheReaderMakesThePlayprintClassOfEachItem) {
    struct { const char *what; MleDwpType type; int expected; } rows[] = {
        { "Actor", MleDppActor::typeId, 3 },
        { "Group", MleDppGroup::typeId, 2 },
        { "GroupRef", MleDppGroupRef::typeId, 1 },
        { "Scene", MleDppScene::typeId, 2 },
        { "Set", MleDppSet::typeId, 2 },
        { "Property", MleDppProperty::typeId, 2 },
        { "RoleBinding", MleDppRoleBinding::typeId, 1 },
        { "RoleAttachment", MleDppRoleAttachment::typeId, 1 },
    };
    for (auto &row : rows) {
        int count = 0;
        MleDwpItem *item = find(row.type, NULL, &count);
        EXPECT_TRUE(item != NULL) << row.what;
        EXPECT_EQ(count, row.expected) << row.what;
    }
}

TEST_F(DppItemsTest, AnActorWritesItsClass) {
    m_out->m_currentActorClass = NULL;
    MleDppActor *b1 = (MleDppActor *)find(MleDppActor::typeId, "b1");
    ASSERT_TRUE(b1 != NULL);
    EXPECT_EQ(((MleDppItem *)b1)->write(m_out), 0);
    // createActor and the index of the class B.
    EXPECT_EQ(finish(), (Bytes{ createActorOpcode, 0x01 }));
    EXPECT_STREQ(m_out->m_currentActorClass, "B");
}

TEST_F(DppItemsTest, APropertyWritesItsOffsetLengthAndValue) {
    m_out->m_currentActorClass = "B";
    MleDppProperty *q = (MleDppProperty *)find(MleDppProperty::typeId, "q");
    ASSERT_TRUE(q != NULL);
    MleDppItem *item = q;
    EXPECT_EQ(item->write(m_out), 0);
    // The offset of B_q (the second property: 1), a length of 4, the value 7.
    EXPECT_EQ(finish(), (Bytes{ setPropertyOffsetOpcode, 0x01, setPropertyLengthOpcode, 0x04,
                                copyPropertyOpcode, 0x00, 0x00, 0x00, 0x07 }));
}

TEST_F(DppItemsTest, ARoleBindingWritesItsSetAndItsRole) {
    MleDppRoleBinding *binding = (MleDppRoleBinding *)find(MleDppRoleBinding::typeId, "R2");
    ASSERT_TRUE(binding != NULL);
    MleDppItem *item = binding;
    EXPECT_EQ(item->write(m_out), 0);
    // setSet and the index of SetB (1), bindRole and no index: R2 is the only
    // Role class in use, so its index is 0, which is written as no bytes.
    EXPECT_EQ(finish(), (Bytes{ setSetOpcode, 0x01, bindRoleOpcode }));
}

// A reference to a Group is written where the Group is, so the reference
// writes nothing. The Role attachment is written only when an Actor Set gave
// it a parent, which a Group does not, so it writes nothing either.
TEST_F(DppItemsTest, AGroupRefAndARoleAttachmentWriteNothing) {
    MleDppGroupRef *ref = (MleDppGroupRef *)find(MleDppGroupRef::typeId, "G2");
    ASSERT_TRUE(ref != NULL);
    EXPECT_EQ(((MleDppItem *)ref)->write(m_out), 0);
    MleDppRoleAttachment *attachment = (MleDppRoleAttachment *)find(MleDppRoleAttachment::typeId, NULL);
    ASSERT_TRUE(attachment != NULL);
    EXPECT_EQ(((MleDppItem *)attachment)->write(m_out), 0);
    EXPECT_EQ(finish(), Bytes());
}

/*** Golden chunk files ***/

// The chunk files of the workprint above, in each byte order, are kept in
// workprints/golden/b and workprints/golden/l. A change of the format of a
// chunk file shows here. They have no dates: nothing has to be masked.
class GoldenChunkTest : public ScratchFixture {};

TEST_F(GoldenChunkTest, ChunkFilesAreTheSameAsTheGoldenFiles) {
    for (const char *tool : { "gengroup", "genscene" })
        ASSERT_FALSE(toolPath(tool).empty()) << tool;
    ASSERT_TRUE(writeFile(scratchFile("Items.dwp"), kItems));
    for (const char *order : { "b", "l" }) {
        SCOPED_TRACE(order);
        std::string flag = std::string("-") + order;
        ToolResult g = runTool("gengroup", { flag, "rehearsal", "Items.dwp", "a.h", "g.h" }, scratch());
        ASSERT_EQ(g.status, 0) << g.output;
        ToolResult s = runTool("genscene", { flag, "rehearsal", "Items.dwp", "s.h" }, scratch());
        ASSERT_EQ(s.status, 0) << s.output;
        for (const char *name : { "G1", "G2", "S1", "S2", "SetA", "SetB" }) {
            SCOPED_TRACE(name);
            Bytes made, golden;
            ASSERT_TRUE(readFile(scratchFile(std::string(name) + ".chk"), made));
            ASSERT_TRUE(readFile(workprintPath((std::string("golden/") + order + "/" + name + ".chk").c_str()), golden));
            EXPECT_EQ(made, golden);
        }
    }
}

// The same workprint with a different tag makes different chunk files: an
// Actor with a tag is in the Group only for a build with the tag.
TEST_F(GoldenChunkTest, ATagChangesTheChunkFiles) {
    ASSERT_FALSE(toolPath("gengroup").empty());
    // The tag follows the type of the item: ( Actor +beta b1 B ).
    std::string text = kItems;
    size_t at = text.find("( Actor b1 B )");
    ASSERT_NE(at, std::string::npos);
    text.replace(at, 7, "( Actor +beta");
    ASSERT_TRUE(writeFile(scratchFile("Items.dwp"), text));
    Bytes with, without;
    ToolResult a = runTool("gengroup", { "-b", "beta", "Items.dwp", "a.h", "g.h" }, scratch());
    ASSERT_EQ(a.status, 0) << a.output;
    ASSERT_TRUE(readFile(scratchFile("G1.chk"), with));
    ToolResult b = runTool("gengroup", { "-b", "other", "Items.dwp", "a.h", "g.h" }, scratch());
    ASSERT_EQ(b.status, 0) << b.output;
    ASSERT_TRUE(readFile(scratchFile("G1.chk"), without));
    EXPECT_NE(with, without);
    EXPECT_GT(with.size(), without.size());
}

// dumpgroup follows the Actors of a Group: the Role of the second Actor is not
// "already defined" by the first, and a Set follows its Actor.
TEST_F(GoldenChunkTest, DumpgroupReadsTheGoldenGroupWithoutErrors) {
    ASSERT_FALSE(toolPath("dumpgroup").empty());
    ToolResult r = runTool("dumpgroup", { "-b", workprintPath("golden/b/G1.chk") }, scratch());
    EXPECT_EQ(r.status, 0) << r.output;
    EXPECT_EQ(r.output.find("ERROR"), std::string::npos) << r.output;
    EXPECT_NE(r.output.find("CreateActor actor=1"), std::string::npos) << r.output;
}
