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



#include <algorithm>
#include <string.h>
#include <unistd.h>
#include <string>
#include <vector>

#include "libdpptest.h"

#include <mle/agopcode.h>
#include <mle/Dpp.h>
#include <mle/DppActorGroupOutput.h>
#include <mle/DppFloat.h>
#include <mle/DppFloat3.h>
#include <mle/DppFloat4.h>
#include <mle/DppInt.h>
#include <mle/DppIntArray.h>
#include <mle/DppFloatArray.h>
#include <mle/DppScalarArray.h>
#include <mle/DppVector3Array.h>
#include <mle/mlArray.h>
#include <mle/mlMalloc.h>
#include <mle/DppEnum.h>
#include <mle/DppMatrix34.h>
#include <mle/DppRotation.h>
#include <mle/DppScalar.h>
#include <mle/DppString.h>
#include <mle/DppTransform.h>
#include <mle/DppVector2.h>
#include <mle/DppVector3.h>
#include <mle/DppVector4.h>
#include <mle/DwpDataUnion.h>
#include <mle/DppSet.h>
#include <mle/DwpFinder.h>
#include <mle/DwpInput.h>
#include <mle/DppSceneOutput.h>
#include <mle/DwpItem.h>

using namespace dpptest;

typedef std::vector<uint8_t> Bytes;

namespace {

// The bytes of an integer in either byte order.
Bytes intBytes(uint32_t v, bool big) {
    Bytes b(4);
    for (int i = 0; i < 4; i++)
        b[big ? 3 - i : i] = (uint8_t)(v >> (8 * i));
    return b;
}

// An index as the playprint has it: groups of seven bits, the highest group
// first. Zero has no bytes at all.
Bytes indexBytes(unsigned long v) {
    Bytes b;
    for (int shift = 28; shift >= 0; shift -= 7)
        if (v >= (1UL << shift) || ! b.empty())
            b.push_back((uint8_t)((v >> shift) & 0x7f));
    return b;
}

// The integer at a place of the bytes.
uint32_t intIn(const Bytes &b, size_t at, bool big) {
    uint32_t v = 0;
    for (int i = 0; i < 4; i++)
        v = (v << 8) | b[at + (big ? i : 3 - i)];
    return v;
}

void append(Bytes &to, const Bytes &from) { to.insert(to.end(), from.begin(), from.end()); }

} // anonymous namespace

// Writes through a MleDppActorGroupOutput into a chunk file of a scratch
// directory. The property is "position" of the Actor Mle2dImgActor of the
// workprint DppImageTest, so the offset of the property is known.
class GroupOutputTest : public ScratchFixture {
  protected:
    void SetUp() override {
        ScratchFixture::SetUp();
        ASSERT_TRUE(initDPPTest());
        m_in = new MleDwpInput;
        ASSERT_EQ(m_in->openFile(workprintPath("dppImageTest/DppImageTest.dwp").c_str()), 0);
        m_root = MleDwpItem::readAll(m_in);
        ASSERT_EQ(m_in->getErrorCount(), 0);
    }

    void TearDown() override {
        delete m_out;
        delete m_root;
        delete m_in;
        MleDppActorGroupOutput::setOutputDirectory(NULL);
        ScratchFixture::TearDown();
    }

    // Make the output, in the byte order and with fixed point or not.
    void makeOutput(bool big, bool fixed, bool openGroupFile = true) {
        m_big = big;
        delete m_out;
        MleDppActorGroupOutput::setOutputDirectory(scratch().c_str());
        m_out = new MleDppActorGroupOutput(m_root, fixed, ! big, 0, NULL);
        char tags[] = "rehearsal", actor[] = "a.h", group[] = "g.h";
        ASSERT_TRUE(m_out->init(tags, actor, group));
        m_out->setScalarFormat(fixed ? ML_SCALAR_FIXED_16_16 : ML_SCALAR_FLOAT);
        if (openGroupFile)
            ASSERT_EQ(m_out->openFile("t.chk"), 0);
        m_out->m_currentActorClass = "Mle2dImgActor";
        m_out->m_currentProperty = "position";
    }

    // Close the file and return what is in it after the header.
    Bytes finish() {
        EXPECT_EQ(m_out->closeFile(), 0);
        Bytes all;
        EXPECT_TRUE(readFile(scratchFile("t.chk"), all));
        EXPECT_GE(all.size(), (size_t)MLE_DPP_CHUNKFILE_HEADER_SIZE + 1);
        return Bytes(all.begin() + MLE_DPP_CHUNKFILE_HEADER_SIZE, all.end());
    }

    // What writeOffsetLength writes for the property, the first time.
    Bytes prefix(int length) {
        Bytes b;
        b.push_back(setPropertyOffsetOpcode);
        append(b, indexBytes(m_out->m_table->actorPropRuntimeName("Mle2dImgActor", "position")));
        b.push_back(setPropertyLengthOpcode);
        append(b, indexBytes(length));
        b.push_back(copyPropertyOpcode);
        return b;
    }

    Bytes ending() { return Bytes(1, endActorGroupOpcode); }

    MleDwpInput *m_in = NULL;
    MleDwpItem *m_root = NULL;
    MleDppActorGroupOutput *m_out = NULL;
    bool m_big = true;
};

/*** The low level writers ***/

TEST_F(GroupOutputTest, IndexesUseSevenBitGroupsHighestFirst) {
    struct { long value; Bytes bytes; } rows[] = {
        { 1, { 0x01 } }, { 127, { 0x7f } }, { 128, { 0x01, 0x00 } },
        { 129, { 0x01, 0x01 } }, { 16383, { 0x7f, 0x7f } },
        { 16384, { 0x01, 0x00, 0x00 } }, { 2097151, { 0x7f, 0x7f, 0x7f } },
        { 2097152, { 0x01, 0x00, 0x00, 0x00 } },
    };
    for (auto &row : rows) {
        makeOutput(true, false);
        ASSERT_EQ(m_out->writeIndex(row.value), 0);
        Bytes body = finish();
        Bytes expected = row.bytes;
        append(expected, ending());
        EXPECT_EQ(body, expected) << "index " << row.value;
        delete m_out;
        m_out = NULL;
    }
}

TEST_F(GroupOutputTest, ZeroIndexWritesNoBytes) {
    // The reader treats a missing index as zero.
    makeOutput(true, false);
    ASSERT_EQ(m_out->writeIndex(0), 0);
    EXPECT_EQ(finish(), ending());
}

TEST_F(GroupOutputTest, IntsAreWrittenInTheByteOrderOfTheOutput) {
    int values[] = { 0, 1, -1, 0x12345678, (int)0x80000000, 0x7fffffff };
    for (bool big : { true, false }) {
        for (int v : values) {
            makeOutput(big, false);
            ASSERT_EQ(m_out->writeInt(v), 0);
            Bytes expected = intBytes((uint32_t)v, big);
            append(expected, ending());
            EXPECT_EQ(finish(), expected) << (big ? "big " : "little ") << v;
            delete m_out;
            m_out = NULL;
        }
    }
}

TEST_F(GroupOutputTest, FloatsAndScalarsAreTheBitsOfAFloatOrFixedPoint) {
    struct { float f; uint32_t floatBits; uint32_t fixed; } rows[] = {
        { 0.0f, 0x00000000, 0x00000000 }, { 1.0f, 0x3f800000, 0x00010000 },
        { -1.0f, 0xbf800000, 0xffff0000 }, { 1.5f, 0x3fc00000, 0x00018000 },
        { -1.5f, 0xbfc00000, 0xfffe8000 }, { 0.25f, 0x3e800000, 0x00004000 },
        { 32767.0f, 0x46fffe00, 0x7fff0000 }, { -32768.0f, 0xc7000000, 0x80000000 },
    };
    for (bool big : { true, false }) {
        for (auto &row : rows) {
            makeOutput(big, false);
            ASSERT_EQ(m_out->writeFloat(row.f), 0);
            ASSERT_EQ(m_out->writeScalar(row.f), 0);
            Bytes expected = intBytes(row.floatBits, big);
            append(expected, intBytes(row.floatBits, big));
            append(expected, ending());
            EXPECT_EQ(finish(), expected) << "float " << row.f;
            delete m_out;
            m_out = NULL;

            makeOutput(big, true);
            ASSERT_EQ(m_out->writeFloat(row.f), 0);
            ASSERT_EQ(m_out->writeScalar(row.f), 0);
            expected = intBytes(row.floatBits, big);
            append(expected, intBytes(row.fixed, big));
            append(expected, ending());
            EXPECT_EQ(finish(), expected) << "fixed " << row.f;
            delete m_out;
            m_out = NULL;
        }
    }
}

TEST_F(GroupOutputTest, TheOffsetAndLengthAreWrittenOnlyWhenTheyChange) {
    makeOutput(true, false);
    m_out->writeOffsetLength(4);
    m_out->writeInt(1);
    m_out->writeOffsetLength(4);
    m_out->writeInt(2);
    Bytes expected = prefix(4);
    append(expected, intBytes(1, true));
    expected.push_back(copyPropertyOpcode);
    append(expected, intBytes(2, true));
    append(expected, ending());
    EXPECT_EQ(finish(), expected);
}

TEST_F(GroupOutputTest, ALengthOfZeroCopiesAMediaRef) {
    makeOutput(true, false);
    m_out->writeOffsetLength(0);
    Bytes expected;
    expected.push_back(setPropertyOffsetOpcode);
    append(expected, indexBytes(m_out->m_table->actorPropRuntimeName("Mle2dImgActor", "position")));
    expected.push_back(copyMediaRefOpcode);
    append(expected, ending());
    EXPECT_EQ(finish(), expected);
}

TEST_F(GroupOutputTest, TheFileStartsWithTheMarkerAndTheOffsetOfTheNames) {
    for (bool big : { true, false }) {
        makeOutput(big, false);
        m_out->writeInt(7);
        ASSERT_EQ(m_out->closeFile(), 0);
        Bytes all;
        ASSERT_TRUE(readFile(scratchFile("t.chk"), all));
        EXPECT_EQ(std::string(all.begin(), all.begin() + 4), big ? "MLBE" : "MLLE");
        // The names follow the data: the int and the end opcode.
        Bytes size(all.begin() + 4, all.begin() + 8);
        EXPECT_EQ(size, intBytes((uint32_t)all.size(), big));
        delete m_out;
        m_out = NULL;
    }
}

/*** Datatypes ***/

// One row for each datatype that writes a fixed number of floats or ints.
// "floats" are the values of the data; the datatype writes them as floats, or
// as 16.16 fixed point if the datatype follows the scalar format.
struct DatatypeRow {
    const char *name;
    int count;            // number of floats
    bool followsFormat;   // fixed point when the output is fixed
};

namespace {

template <class T> void writeData(MleDppActorGroupOutput *out, void *data) {
    T type;
    MleDwpDataUnion u;
    u.m_u.v = data;
    EXPECT_EQ(type.write(out, &u), 0);
}

typedef void (*WriteFn)(MleDppActorGroupOutput *, void *);

struct VectorType {
    const char *name;
    WriteFn write;
    int count;
    bool followsFormat;
};

const VectorType kVectorTypes[] = {
    { "MlVector2",   writeData<MleDppVector2>,   2,  true  },
    { "MlVector3",   writeData<MleDppVector3>,   3,  true  },
    { "MlVector4",   writeData<MleDppVector4>,   4,  true  },
    { "MlRotation",  writeData<MleDppRotation>,  4,  true  },
    { "MlTransform", writeData<MleDppTransform>, 12, true  },
    { "MlFloat3",    writeData<MleDppFloat3>,    3,  false },
    { "MlFloat4",    writeData<MleDppFloat4>,    4,  false },
    { "MlMatrix34",  writeData<MleDppMatrix34>,  12, false },
};

} // anonymous namespace

TEST_F(GroupOutputTest, VectorTypesWriteTheirFloatsInEachFormatAndByteOrder) {
    const float values[12] = { 0.0f, 1.5f, -1.5f, 100.25f, -0.125f, 3.0f,
                               -7.0f, 0.5f, 2.0f, -2.0f, 1000.0f, -1000.0f };
    for (const VectorType &t : kVectorTypes) {
        for (bool big : { true, false }) {
            for (bool fixed : { false, true }) {
                makeOutput(big, fixed);
                float data[12];
                memcpy(data, values, sizeof data);
                t.write(m_out, data);

                Bytes expected = prefix(t.count * 4);
                for (int i = 0; i < t.count; i++) {
                    uint32_t bits;
                    if (fixed && t.followsFormat)
                        bits = (uint32_t)(int32_t)(values[i] * 65536.0f);
                    else
                        memcpy(&bits, &values[i], 4);
                    append(expected, intBytes(bits, big));
                }
                append(expected, ending());
                EXPECT_EQ(finish(), expected) << t.name << (big ? " big" : " little")
                                              << (fixed ? " fixed" : " float");
                delete m_out;
                m_out = NULL;
            }
        }
    }
}

TEST_F(GroupOutputTest, IntFloatScalarAndEnumWriteFourBytes) {
    for (bool big : { true, false }) {
        // int and enum: the int.
        for (int v : { 0, 1, -1, 2147483647, (int)0x80000000 }) {
            makeOutput(big, false);
            MleDppInt intType;
            MleDppEnum enumType;
            MleDwpDataUnion u;
            u.m_u.i = v;
            EXPECT_EQ(intType.write(m_out, &u), 0);
            EXPECT_EQ(enumType.write(m_out, &u), 0);
            Bytes expected = prefix(4);
            append(expected, intBytes((uint32_t)v, big));
            expected.push_back(copyPropertyOpcode);
            append(expected, intBytes((uint32_t)v, big));
            append(expected, ending());
            EXPECT_EQ(finish(), expected) << v;
            delete m_out;
            m_out = NULL;
        }
        // float: the bits of the float; scalar: follows the scalar format.
        for (bool fixed : { false, true }) {
            for (float f : { 0.0f, 1.5f, -1.5f, 1.0e-3f, 12345.678f }) {
                makeOutput(big, fixed);
                MleDppFloat floatType;
                MleDppScalar scalarType;
                MleDwpDataUnion u;
                u.m_u.f = f;
                EXPECT_EQ(floatType.write(m_out, &u), 0);
                EXPECT_EQ(scalarType.write(m_out, &u), 0);
                uint32_t bits;
                memcpy(&bits, &f, 4);
                Bytes expected = prefix(4);
                append(expected, intBytes(bits, big));
                expected.push_back(copyPropertyOpcode);
                append(expected, intBytes(fixed ? (uint32_t)(int32_t)(f * 65536.0f) : bits, big));
                append(expected, ending());
                EXPECT_EQ(finish(), expected) << f << (fixed ? " fixed" : " float");
                delete m_out;
                m_out = NULL;
            }
        }
    }
}

TEST_F(GroupOutputTest, StringsAreWrittenWithTheirLength) {
    for (const char *s : { "a", "hello", "with spaces and 1234" }) {
        makeOutput(true, false);
        MleDppString type;
        MleDwpDataUnion u;
        u.m_u.v = (void *)s;
        EXPECT_EQ(type.write(m_out, &u), 0);
        Bytes expected;
        expected.push_back(setPropertyOffsetOpcode);
        append(expected, indexBytes(m_out->m_table->actorPropRuntimeName("Mle2dImgActor", "position")));
        expected.push_back(copyDynamicPropertyOpcode);
        append(expected, intBytes((uint32_t)strlen(s), true));
        expected.insert(expected.end(), s, s + strlen(s));
        append(expected, ending());
        EXPECT_EQ(finish(), expected) << s;
        delete m_out;
        m_out = NULL;
    }
}

TEST_F(GroupOutputTest, ANullStringIsWrittenWithALengthOfZero) {
    makeOutput(true, false);
    MleDppString type;
    MleDwpDataUnion u;
    u.m_u.v = NULL;
    EXPECT_EQ(type.write(m_out, &u), 0);
    Bytes body = finish();
    ASSERT_GE(body.size(), 6u);
    EXPECT_EQ(body[body.size() - 6], copyDynamicPropertyOpcode);
    EXPECT_EQ(Bytes(body.end() - 5, body.end() - 1), intBytes(0, true));
}

/*** Arrays ***/

namespace {

// An array as the workprint reader builds it: the elements are in a block of
// bytes, and the array owns the block.
MleArray<char> *makeArray(int count, int elementSize, const void *elements) {
    if (count <= 0)
        return new MleArray<char>();
    char *block = (char *)mlMalloc(count * elementSize);
    memcpy(block, elements, count * elementSize);
    return new MleArray<char>(count, block);
}

} // anonymous namespace

TEST_F(GroupOutputTest, ArraysWriteTheCountAndTheElements) {
    // 2000 is more than the 7 bit and 14 bit boundaries of the counts.
    for (int count : { 0, 1, 2, 127, 128, 2000 }) {
        for (bool big : { true, false }) {
            for (bool fixed : { false, true }) {
                std::vector<int> ints(count);
                std::vector<float> floats(count), vectors(count * 3);
                for (int i = 0; i < count; i++) {
                    ints[i] = i * 37 - 1000;
                    floats[i] = i * 0.5f - 100.0f;
                }
                for (int i = 0; i < count * 3; i++)
                    vectors[i] = i * 0.25f - 50.0f;

                struct Kind {
                    const char *name;
                    int elementSize;
                    int perElement;           // 4 byte values for each element
                    bool followsFormat;       // fixed point when the output is fixed
                    const void *elements;
                } kinds[] = {
                    { "int",     4,  1, false, ints.data() },
                    { "float",   4,  1, false, floats.data() },
                    { "scalar",  4,  1, true,  floats.data() },
                    { "vector3", 12, 3, true,  vectors.data() },
                };
                for (const Kind &k : kinds) {
                    makeOutput(big, fixed);
                    MleArray<char> *array = makeArray(count, k.elementSize, k.elements);
                    MleDwpDataUnion u;
                    u.m_u.v = array;
                    int status = 1;
                    if (! strcmp(k.name, "int"))
                        { MleDppIntArray t; status = t.write(m_out, &u); }
                    else if (! strcmp(k.name, "float"))
                        { MleDppFloatArray t; status = t.write(m_out, &u); }
                    else if (! strcmp(k.name, "scalar"))
                        { MleDppScalarArray t; status = t.write(m_out, &u); }
                    else
                        { MleDppVector3Array t; status = t.write(m_out, &u); }
                    EXPECT_EQ(status, 0);
                    delete array;

                    Bytes expected;
                    expected.push_back(setPropertyOffsetOpcode);
                    append(expected, indexBytes(m_out->m_table->actorPropRuntimeName(
                        "Mle2dImgActor", "position")));
                    expected.push_back(setPropertyLengthOpcode);
                    append(expected, indexBytes(k.elementSize));
                    expected.push_back(copyArrayPropertyOpcode);
                    append(expected, intBytes((uint32_t)count, big));
                    for (int i = 0; i < count * k.perElement; i++) {
                        uint32_t bits;
                        if (! strcmp(k.name, "int"))
                            bits = (uint32_t)ints[i];
                        else if (fixed && k.followsFormat)
                            bits = (uint32_t)(int32_t)(((const float *)k.elements)[i] * 65536.0f);
                        else
                            memcpy(&bits, &((const float *)k.elements)[i], 4);
                        append(expected, intBytes(bits, big));
                    }
                    append(expected, ending());
                    EXPECT_EQ(finish(), expected)
                        << k.name << " x" << count << (big ? " big" : " little")
                        << (fixed ? " fixed" : " float");
                    delete m_out;
                    m_out = NULL;
                }
            }
        }
    }
}

/*** Scenes ***/

// The same low level writers for a Scene chunk file.
class SceneOutputTest : public ScratchFixture {
  protected:
    void SetUp() override {
        ScratchFixture::SetUp();
        ASSERT_TRUE(initDPPTest());
        m_in = new MleDwpInput;
        ASSERT_EQ(m_in->openFile(workprintPath("dppImageTest/DppImageTest.dwp").c_str()), 0);
        m_root = MleDwpItem::readAll(m_in);
        ASSERT_EQ(m_in->getErrorCount(), 0);
    }

    void TearDown() override {
        delete m_out;
        delete m_root;
        delete m_in;
        MleDppSceneOutput::setOutputDirectory(NULL);
        ScratchFixture::TearDown();
    }

    void makeOutput(bool big, bool fixed) {
        delete m_out;
        MleDppSceneOutput::setOutputDirectory(scratch().c_str());
        m_out = new MleDppSceneOutput(m_root, fixed, ! big, 0, NULL);
        char tags[] = "rehearsal", scene[] = "s.h";
        ASSERT_TRUE(m_out->init(tags, scene));
        ASSERT_EQ(m_out->openFile("s.chk"), 0);
    }

    // Close the file; return everything in it, and check the header.
    Bytes finish(bool big) {
        EXPECT_EQ(m_out->closeFile(), 0);
        Bytes all;
        EXPECT_TRUE(readFile(scratchFile("s.chk"), all));
        EXPECT_GE(all.size(), (size_t)MLE_DPP_CHUNKFILE_HEADER_SIZE);
        if (all.size() < (size_t)MLE_DPP_CHUNKFILE_HEADER_SIZE)
            return Bytes();
        EXPECT_EQ(std::string(all.begin(), all.begin() + 4), big ? "MLBE" : "MLLE");
        // With no names the offset of the names is the size of the file.
        EXPECT_EQ(Bytes(all.begin() + 4, all.begin() + 8), intBytes((uint32_t)all.size(), big));
        return Bytes(all.begin() + MLE_DPP_CHUNKFILE_HEADER_SIZE, all.end());
    }

    MleDwpInput *m_in = NULL;
    MleDwpItem *m_root = NULL;
    MleDppSceneOutput *m_out = NULL;
};

TEST_F(SceneOutputTest, IndexesIntsAndOpcodesAreWrittenLikeTheGroupOutput) {
    for (bool big : { true, false }) {
        makeOutput(big, false);
        Bytes expected;
        for (long index : { 1L, 127L, 128L, 16384L }) {
            ASSERT_EQ(m_out->writeIndex(index), 0);
            append(expected, indexBytes(index));
        }
        ASSERT_EQ(m_out->writeIndex(0), 0);       // no bytes
        for (int v : { 0, -1, 0x12345678 }) {
            ASSERT_EQ(m_out->writeInt(v), 0);
            append(expected, intBytes((uint32_t)v, big));
        }
        ASSERT_EQ(m_out->writeChar((char)0x8a), 0);
        expected.push_back(0x8a);
        EXPECT_EQ(finish(big), expected) << (big ? "big" : "little");
        delete m_out;
        m_out = NULL;
    }
}

TEST_F(SceneOutputTest, FloatsAndScalarsFollowTheFixedPointFlag) {
    struct { float f; uint32_t floatBits; uint32_t fixed; } rows[] = {
        { 0.0f, 0x00000000, 0x00000000 }, { 1.5f, 0x3fc00000, 0x00018000 },
        { -1.5f, 0xbfc00000, 0xfffe8000 }, { 32767.0f, 0x46fffe00, 0x7fff0000 },
        { -32768.0f, 0xc7000000, 0x80000000 },
    };
    for (bool big : { true, false }) {
        for (bool fixed : { false, true }) {
            for (auto &row : rows) {
                makeOutput(big, fixed);
                ASSERT_EQ(m_out->writeFloat(row.f), 0);
                ASSERT_EQ(m_out->writeScalar(row.f), 0);
                Bytes expected = intBytes(row.floatBits, big);
                append(expected, intBytes(fixed ? row.fixed : row.floatBits, big));
                EXPECT_EQ(finish(big), expected) << row.f << (fixed ? " fixed" : " float");
                delete m_out;
                m_out = NULL;
            }
        }
    }
}

/*** Datatypes of the tools, and the readers ***/

// gengroup reads a workprint that has each datatype, and writes a chunk file.
class DatatypesOfTheToolsTest : public ScratchFixture {};

TEST_F(DatatypesOfTheToolsTest, GengroupReadsEveryDatatype) {
    ASSERT_FALSE(toolPath("gengroup").empty());
    struct { const char *type; const char *value; } rows[] = {
        { "int", "7" }, { "float", "1.5" }, { "MlScalar", "1.5" },
        { "MlVector2", "1 2" }, { "MlVector3", "1 2 3" }, { "MlVector4", "1 2 3 4" },
        { "MlRotation", "0 0 0 1" },
        { "MlTransform", "1 0 0 0 1 0 0 0 1 0 0 0" }, { "MlMatrix34", "1 0 0 0 1 0 0 0 1 0 0 0" },
        { "float3", "1 2 3" }, { "float4", "1 2 3 4" }, { "string", "\"x\"" }, { "void*", "0" },
        { "IntArray", "[ 1 , 2 ]" }, { "FloatArray", "[ 1 , 2 ]" },
        { "ScalarArray", "[ 1 , 2 ]" }, { "Vector3Array", "[ 1 2 3 , 4 5 6 ]" },
    };
    std::string failed;
    for (auto &row : rows) {
        // A file name cannot have the '*' of void* on Windows.
        std::string name = row.type;
        std::replace(name.begin(), name.end(), '*', '_');
        std::string dwp = scratchFile(name + ".dwp");
        std::string text = std::string("#DWP 1.0 ascii\n") +
            "( ActorDef A1 ( HeaderFile a.h ) ( PropertyDef p " + row.type + " ) )\n" +
            "( Scene S1 MleScene ( HeaderFile s.h ) ( Group G1 MleGroup ( HeaderFile g.h )\n" +
            "  ( Actor a1 A1 ( Property p " + row.type + " " + row.value + " ) ) ) )\n";
        ASSERT_TRUE(writeFile(dwp, text));
        ToolResult g = runTool("gengroup", { "-b", "none", dwp, "a.h", "g.h" }, scratch());
        // A void* names a MediaRef, so the value of the test is not a good one:
        // for it the type only has to be found.
        bool isVoidStar = ! strcmp(row.type, "void*");
        if ((! isVoidStar && g.status != 0) ||
            g.output.find("MleDsoLoader") != std::string::npos)
            failed += std::string(" ") + row.type;
    }
    EXPECT_EQ(failed, "") << "gengroup cannot read these datatypes";
}

// The tools write the values of the workprint, and dumpgroup reads them back.
class GroupRoundTripTest : public ScratchFixture {
  protected:
    // Master the workprint and dump the Group, in a byte order.
    std::string masterAndDump(bool big, bool fixed) {
        std::vector<std::string> args = { big ? "-b" : "-l" };
        if (fixed)
            args.push_back("-f");
        for (const std::string &a : { std::string("none"), workprintPath("groupOutput/AllTypes.dwp"),
                                      std::string("a.h"), std::string("g.h") })
            args.push_back(a);
        ToolResult g = runTool("gengroup", args, scratch());
        EXPECT_EQ(g.status, 0) << g.output;
        ToolResult d = runTool("dumpgroup", { big ? "-b" : "-l", "allGroup.chk" }, scratch());
        EXPECT_EQ(d.status, 0) << d.output;
        return d.output;
    }

    static std::string data(const Bytes &b) {
        std::string s = "Data";
        char buf[8];
        for (uint8_t x : b) {
            snprintf(buf, sizeof buf, " %02x", x);
            s += buf;
        }
        return s;
    }
};

TEST_F(GroupRoundTripTest, TheDumpHasTheValuesOfTheWorkprintInEachByteOrderAndFormat) {
    ASSERT_FALSE(toolPath("gengroup").empty());
    ASSERT_FALSE(toolPath("dumpgroup").empty());
    for (bool big : { true, false }) {
        for (bool fixed : { false, true }) {
            std::string dump = masterAndDump(big, fixed);
            std::string where = std::string(big ? "big" : "little") + (fixed ? " fixed" : " float");
            auto has = [&](const Bytes &b) {
                return dump.find(data(b)) != std::string::npos;
            };
            auto with = [&](std::initializer_list<uint32_t> ints) {
                Bytes b;
                for (uint32_t v : ints)
                    append(b, intBytes(v, big));
                return b;
            };
            // int -2 and the float 1.5.
            EXPECT_TRUE(has(with({ 0xfffffffe }))) << where << "\n" << dump;
            EXPECT_TRUE(has(with({ 0x3fc00000 }))) << where << "\n" << dump;
            // The scalar -0.25, and the vector with the values 1 and 2.
            EXPECT_TRUE(has(with({ fixed ? 0xffffc000u : 0xbe800000u }))) << where << "\n" << dump;
            EXPECT_TRUE(has(with({ fixed ? 0x00010000u : 0x3f800000u,
                                   fixed ? 0x00020000u : 0x40000000u }))) << where << "\n" << dump;
            // The string.
            EXPECT_NE(dump.find("# \"hello\""), std::string::npos) << where;
            EXPECT_NE(dump.find("length=16"), std::string::npos) << where;
            // The array: 1, 2 and 300.
            EXPECT_NE(dump.find("CopyArrayProperty"), std::string::npos) << where;
            EXPECT_TRUE(has(with({ 1, 2 }))) << where << "\n" << dump;
        }
    }
}

/*** Set chunk files ***/

TEST_F(GroupOutputTest, ASetChunkFileHasTheSetAndItsProperties) {
    for (bool big : { true, false }) {
        for (bool fixed : { false, true }) {
            makeOutput(big, fixed, false);
            MleDwpFinder finder(MleDppSet::typeId, NULL, 1);
            finder.find(m_root);
            ASSERT_EQ(finder.getNumItems(), 1);
            MleDppSet *set = (MleDppSet *)finder.getItems()[0];
            ASSERT_EQ(set->write(m_out), 0);

            Bytes all;
            ASSERT_TRUE(readFile(scratchFile("MySet.chk"), all));
            ASSERT_GE(all.size(), (size_t)MLE_DPP_CHUNKFILE_HEADER_SIZE);
            EXPECT_EQ(std::string(all.begin(), all.begin() + 4), big ? "MLBE" : "MLLE");
            // The size of the Set chunk file is the size of the file.
            EXPECT_EQ(Bytes(all.begin() + 4, all.begin() + 8), intBytes((uint32_t)all.size(), big));

            MleDppTblMgr *t = m_out->m_table;
            Bytes expected;
            expected.push_back(createSetOpcode);
            append(expected, indexBytes(t->setRuntimeName("MySet")));
            // position (0 0) and size (640 480), both MlVector2, as the Set class has them.
            const float values[2][2] = { { 0.0f, 0.0f }, { 640.0f, 480.0f } };
            const char *names[2] = { "position", "size" };
            for (int i = 0; i < 2; i++) {
                expected.push_back(setPropertyOffsetOpcode);
                append(expected, indexBytes(t->setPropRuntimeName("Mle2dSet", names[i])));
                if (i == 0) {
                    expected.push_back(setPropertyLengthOpcode);
                    append(expected, indexBytes(8));
                }
                expected.push_back(copyPropertyOpcode);
                for (float f : values[i]) {
                    uint32_t bits;
                    if (fixed)
                        bits = (uint32_t)(int32_t)(f * 65536.0f);
                    else
                        memcpy(&bits, &f, 4);
                    append(expected, intBytes(bits, big));
                }
            }
            expected.push_back(endSetOpcode);
            EXPECT_EQ(Bytes(all.begin() + MLE_DPP_CHUNKFILE_HEADER_SIZE, all.end()), expected)
                << (big ? "big" : "little") << (fixed ? " fixed" : " float");
            delete m_out;
            m_out = NULL;
        }
    }
}

/*** Media references and Scenes, through the tools ***/

namespace {

// The text of a workprint with an Actor for each name in "refs", whose image
// is the MediaRef of that name, and "count" MediaRefs named m000, m001, ...
std::string mediaRefWorkprint(int count, const std::vector<int> &refs) {
    char buf[160];
    std::string t = "#DWP 1.0 ascii\n"
        "( ActorDef A1 ( HeaderFile a.h )\n"
        "  ( PropertyDef image MediaRef ( MediaRefClass data MleImageMediaRef ) ) )\n"
        "( Scene S1 MleScene ( HeaderFile s.h ) ( Group G1 MleGroup ( HeaderFile g.h )\n";
    for (size_t i = 0; i < refs.size(); i++) {
        snprintf(buf, sizeof buf, "  ( Actor a%zu A1 ( Property image MediaRef m%03d ) )\n", i, refs[i]);
        t += buf;
    }
    t += ") )\n";
    for (int i = 0; i < count; i++) {
        snprintf(buf, sizeof buf, "( MediaRef m%03d MleImageMediaRef\n", i);
        t += buf;
        snprintf(buf, sizeof buf, "  ( MediaRefSource ( Media 0 n%03d media/n%03d.png ) )\n", i, i);
        t += buf;
        snprintf(buf, sizeof buf, "  ( MediaRefTarget 0 ( Media 0 n%03d media/n%03d.png ) ) )\n", i, i);
        t += buf;
    }
    return t;
}

} // anonymous namespace

class MediaRefOutputTest : public ScratchFixture {};

TEST_F(MediaRefOutputTest, AMediaRefIsWrittenAsItsIndexInTheSortedNames) {
    ASSERT_FALSE(toolPath("gengroup").empty());
    ASSERT_FALSE(toolPath("dumpgroup").empty());
    // 130 MediaRefs: the indexes 127 and 128 are the boundary of a one byte index.
    std::vector<int> refs = { 129, 0, 128, 127, 5 };
    ASSERT_TRUE(writeFile(scratchFile("m.dwp"), mediaRefWorkprint(130, refs)));
    for (bool big : { true, false }) {
        ToolResult g = runTool("gengroup", { big ? "-b" : "-l", "none", scratchFile("m.dwp"), "a.h", "g.h" },
                               scratch());
        ASSERT_EQ(g.status, 0) << g.output;
        ToolResult d = runTool("dumpgroup", { big ? "-b" : "-l", "G1.chk" }, scratch());
        ASSERT_EQ(d.status, 0) << d.output;
        // The actors, in order, copy the MediaRefs of the workprint by index.
        std::string expected;
        size_t at = 0;
        for (int ref : refs) {
            at = d.output.find("CopyMediaRef mediaref=", at);
            ASSERT_NE(at, std::string::npos) << d.output;
            at += strlen("CopyMediaRef mediaref=");
            EXPECT_EQ(atoi(d.output.c_str() + at), ref) << (big ? "big" : "little");
        }
        EXPECT_EQ(d.output.find("ERROR"), std::string::npos) << d.output;
    }
}

TEST_F(MediaRefOutputTest, AMediaRefThatIsNotInTheWorkprintIsAnError) {
    ASSERT_FALSE(toolPath("gengroup").empty());
    std::string text = mediaRefWorkprint(2, { 0 });
    size_t at = text.find("MediaRef m000 )");
    ASSERT_NE(at, std::string::npos);
    text.replace(at, strlen("MediaRef m000 )"), "MediaRef nothere )");
    ASSERT_TRUE(writeFile(scratchFile("m.dwp"), text));
    ToolResult g = runTool("gengroup", { "-b", "none", scratchFile("m.dwp"), "a.h", "g.h" }, scratch());
    EXPECT_EQ(g.signal, 0) << g.output;
    EXPECT_EQ(g.status, 1) << g.output;
    EXPECT_NE(g.output.find("nothere"), std::string::npos)
        << "the error names the MediaRef: " << g.output;
    EXPECT_NE(access(scratchFile("G1.chk").c_str(), F_OK), 0)
        << "no chunk file is left with a wrong reference";
}

class SceneRoundTripTest : public ScratchFixture {};

TEST_F(SceneRoundTripTest, ASceneChunkFileHasTheClassAndTheGroupIndexes) {
    ASSERT_FALSE(toolPath("genscene").empty());
    ASSERT_FALSE(toolPath("dumpscene").empty());
    const char *text = "#DWP 1.0 ascii\n"
        "( ActorDef A1 ( HeaderFile a.h ) ( PropertyDef p int ) )\n"
        "( Scene S1 MleScene ( HeaderFile s.h )\n"
        "  ( Group G1 MleGroup ( HeaderFile g.h ) ( Actor a1 A1 ( Property p int 1 ) ) )\n"
        "  ( Group G2 MleGroup ( HeaderFile g.h ) ( Actor a2 A1 ( Property p int 2 ) ) )\n"
        "  ( Group G3 MleGroup ( HeaderFile g.h ) ( Actor a3 A1 ( Property p int 3 ) ) ) )\n"
        "( Scene S2 MleScene ( HeaderFile s.h )\n"
        "  ( Group G4 MleGroup ( HeaderFile g.h ) ( Actor a4 A1 ( Property p int 4 ) ) ) )\n";
    ASSERT_TRUE(writeFile(scratchFile("s.dwp"), text));
    for (bool big : { true, false }) {
        ToolResult g = runTool("genscene", { big ? "-b" : "-l", "none", scratchFile("s.dwp"), "s.h" }, scratch());
        ASSERT_EQ(g.status, 0) << g.output;
        struct { const char *file; std::vector<uint32_t> ints; } rows[] = {
            { "S1.chk", { 0, 3, 0, 1, 2 } },   // class, number of groups, group indexes
            { "S2.chk", { 0, 1, 3 } },
        };
        for (auto &row : rows) {
            Bytes all;
            ASSERT_TRUE(readFile(scratchFile(row.file), all));
            ASSERT_GE(all.size(), (size_t)MLE_DPP_CHUNKFILE_HEADER_SIZE + row.ints.size() * 4);
            EXPECT_EQ(std::string(all.begin(), all.begin() + 4), big ? "MLBE" : "MLLE");
            EXPECT_EQ(intIn(all, 4, big), (uint32_t)(MLE_DPP_CHUNKFILE_HEADER_SIZE + row.ints.size() * 4));
            for (size_t i = 0; i < row.ints.size(); i++)
                EXPECT_EQ(intIn(all, MLE_DPP_CHUNKFILE_HEADER_SIZE + i * 4, big), row.ints[i])
                    << row.file << " int " << i << (big ? " big" : " little");
            ToolResult d = runTool("dumpscene", { big ? "-b" : "-l", row.file }, scratch());
            EXPECT_EQ(d.status, 0) << d.output;
            EXPECT_NE(d.output.find("Number of Groups: " + std::to_string(row.ints[1])), std::string::npos)
                << d.output;
        }
    }
}
