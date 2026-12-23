// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2016 - 2018 Wizzer Works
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

// Tests of MlePtrDict, the hash table that maps a pointer to a pointer, and
// of MlePtrDictPool, the pool that it takes its entries from.

// The header comes first: it has to compile without another header before it
// (it used size_t without declaring it).
// Include system header files.
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stddef.h>
#include <string>
#include <vector>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/mlMalloc.h"
#include "mle/3danim.h"

#include "fixtures.h"

// An animation registry file is the memory image of the registry: the
// header with a table of offsets, then the animations (a name, the number of
// sequences and of frames), each followed by its sequences (a name, the
// parent, the start frame, the type, and the frames).

namespace {

struct SequenceSpec { const char *name; unsigned short startFrame; };
struct AnimationSpec { const char *name; unsigned long numFrames; std::vector<SequenceSpec> sequences; };

size_t headerSize(size_t numAnimations)
{
    return offsetof(Mle3dAnimationRegistry, m_animationOffset)
        + numAnimations * sizeof(unsigned long);
}

size_t sequenceSize(unsigned long numFrames)
{
    return sizeof(Mle3dSequence) + (numFrames - 1) * sizeof(MlTransform);
}

size_t animationSize(const AnimationSpec &a)
{
    return MLE_NAME_LENGTH + 2 * sizeof(unsigned long)
        + a.sequences.size() * sequenceSize(a.numFrames);
}

// The value of element (row, column) of frame f of sequence s.
float frameValue(size_t s, size_t f, int row, int column)
{
    return (float)(1000 * s + 100 * f + 10 * row + column);
}

#if defined(_MSC_VER)
#define MLERT_NOINLINE __declspec(noinline)
#else
#define MLERT_NOINLINE __attribute__((noinline))
#endif

// Copies a name into a name field of the registry. It is not inlined: the
// compiler cannot see the size of the buffer that the field is in, and warns.
MLERT_NOINLINE void putName(char *field, const char *name)
{
    strncpy(field, name, MLE_NAME_LENGTH - 1);
    field[MLE_NAME_LENGTH - 1] = 0;
}

// The bytes of a registry file.
std::vector<char> makeRegistry(const std::vector<AnimationSpec> &animations)
{
    size_t size = headerSize(animations.size());
    if (size < sizeof(Mle3dAnimationRegistry))
        size = sizeof(Mle3dAnimationRegistry);
    std::vector<size_t> offsets;
    for (size_t i = 0; i < animations.size(); i++)
    {
        offsets.push_back(size);
        size += animationSize(animations[i]);
    }
    std::vector<char> bytes(size, 0);
    Mle3dAnimationRegistry *registry = (Mle3dAnimationRegistry *)&bytes[0];
    memcpy(&registry->m_magicNumber, MLE_3D_ANIM_MAGIC, strlen(MLE_3D_ANIM_MAGIC) + 1);
    putName(registry->m_name, "registry");
    registry->m_numAnimations = animations.size();
    for (size_t i = 0; i < animations.size(); i++)
    {
        registry->m_animationOffset[i] = offsets[i];
        const AnimationSpec &a = animations[i];
        Mle3dAnimation *animation = (Mle3dAnimation *)&bytes[offsets[i]];
        putName(animation->m_name, a.name);
        animation->m_numSequences = a.sequences.size();
        animation->m_numFrames = a.numFrames;
        char *p = &bytes[offsets[i]] + MLE_NAME_LENGTH + 2 * sizeof(unsigned long);
        for (size_t s = 0; s < a.sequences.size(); s++)
        {
            Mle3dSequence *sequence = (Mle3dSequence *)(p + s * sequenceSize(a.numFrames));
            putName(sequence->m_name, a.sequences[s].name);
            sequence->m_parent = s;
            sequence->m_startFrame = a.sequences[s].startFrame;
            sequence->m_type = 7;
            for (size_t f = 0; f < a.numFrames; f++)
                for (int row = 0; row < 4; row++)
                    for (int column = 0; column < 3; column++)
                        sequence->m_frame[f][row][column] = ML_SCALAR(frameValue(s, f, row, column));
        }
    }
    return bytes;
}

std::string writeFile(const std::string &name, const void *data, size_t size)
{
    // Each test is a process of its own, and they run at the same time.
    std::string path = ::testing::TempDir() + std::to_string(getpid()) + "_" + name;
    FILE *f = fopen(path.c_str(), "wb");
    if (size)
        fwrite(data, size, 1, f);
    fclose(f);
    return path;
}

std::string writeRegistry(const std::vector<char> &bytes)
{
    return writeFile("mlert_anim.reg", &bytes[0], bytes.size());
}

Mle3dAnimationRegistry *readFile(const std::string &path)
{
    return Mle3dAnimationRegistry::read((char *)path.c_str());
}

std::vector<AnimationSpec> twoAnimations()
{
    AnimationSpec walk = { "walk", 3, { { "hip", 0 }, { "knee", 5 } } };
    AnimationSpec wave = { "wave", 2, { { "arm", 1 } } };
    return { walk, wave };
}

}

TEST(AnimationTest, TheAnimationsAreFoundByIndexAndByName)
{
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry(twoAnimations())));
    ASSERT_TRUE(registry != NULL);
    EXPECT_STREQ("registry", registry->m_name);
    ASSERT_EQ(2u, registry->m_numAnimations);
    Mle3dAnimation *walk = Mle3dAnimationRegistry::getAnimation(registry, 0u);
    Mle3dAnimation *wave = Mle3dAnimationRegistry::getAnimation(registry, 1u);
    ASSERT_TRUE(walk && wave);
    EXPECT_STREQ("walk", walk->m_name);
    EXPECT_STREQ("wave", wave->m_name);
    EXPECT_EQ(walk, Mle3dAnimationRegistry::getAnimation(registry, (char *)"walk"));
    EXPECT_EQ(wave, Mle3dAnimationRegistry::getAnimation(registry, (char *)"wave"));
    EXPECT_TRUE(Mle3dAnimationRegistry::getAnimation(registry, 2u) == NULL);
    EXPECT_TRUE(Mle3dAnimationRegistry::getAnimation(registry, (char *)"run") == NULL);
    mlFree(registry);
}

TEST(AnimationTest, TheSequencesAreFoundByIndexAndByNameWithTheirFrames)
{
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry(twoAnimations())));
    ASSERT_TRUE(registry != NULL);
    Mle3dAnimation *walk = Mle3dAnimationRegistry::getAnimation(registry, (char *)"walk");
    ASSERT_TRUE(walk != NULL);
    EXPECT_EQ(2u, walk->m_numSequences);
    EXPECT_EQ(3u, walk->m_numFrames);
    Mle3dSequence *hip = Mle3dAnimation::getSequence(walk, 0u);
    Mle3dSequence *knee = Mle3dAnimation::getSequence(walk, 1u);
    ASSERT_TRUE(hip && knee);
    EXPECT_STREQ("hip", hip->m_name);
    EXPECT_STREQ("knee", knee->m_name);
    EXPECT_EQ(5, knee->m_startFrame);
    EXPECT_EQ(1u, knee->m_parent);
    EXPECT_EQ(7, knee->m_type);
    // Every frame of every sequence (the size of a sequence depends on the
    // number of frames of the animation).
    for (int f = 0; f < 3; f++)
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 3; column++)
            {
                EXPECT_FLOAT_EQ(frameValue(0, f, row, column), mlScalarToFloat(hip->m_frame[f][row][column]));
                EXPECT_FLOAT_EQ(frameValue(1, f, row, column), mlScalarToFloat(knee->m_frame[f][row][column]));
            }
    EXPECT_EQ(knee, Mle3dAnimation::getSequence(walk, (char *)"knee"));
    EXPECT_TRUE(Mle3dAnimation::getSequence(walk, (char *)"elbow") == NULL);
    EXPECT_TRUE(Mle3dAnimation::getSequence(walk, (char *)"") == NULL);
    Mle3dSequence *arm = Mle3dAnimation::getSequence(
        Mle3dAnimationRegistry::getAnimation(registry, 1u), 0u);
    ASSERT_TRUE(arm != NULL);
    EXPECT_STREQ("arm", arm->m_name);
    EXPECT_FLOAT_EQ(frameValue(0, 1, 3, 2), mlScalarToFloat(arm->m_frame[1][3][2]));
    mlFree(registry);
}

// An index past the last sequence gives NULL (it gave memory past the
// animation).
TEST(AnimationTest, ASequenceIndexThatIsNotThereGivesNull)
{
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry(twoAnimations())));
    ASSERT_TRUE(registry != NULL);
    Mle3dAnimation *walk = Mle3dAnimationRegistry::getAnimation(registry, 0u);
    EXPECT_TRUE(Mle3dAnimation::getSequence(walk, 2u) == NULL);
    mlFree(registry);
}

TEST(AnimationTest, TheSequenceListHasEverySequence)
{
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry(twoAnimations())));
    ASSERT_TRUE(registry != NULL);
    Mle3dAnimation *walk = Mle3dAnimationRegistry::getAnimation(registry, 0u);
    Mle3dSequence **list = Mle3dAnimation::getSequenceList(walk);
    ASSERT_TRUE(list != NULL);
    EXPECT_EQ(Mle3dAnimation::getSequence(walk, 0u), list[0]);
    EXPECT_EQ(Mle3dAnimation::getSequence(walk, 1u), list[1]);
    delete [] list;
    mlFree(registry);
}

TEST(AnimationTest, NoRegistryOrNoNameGivesNull)
{
    EXPECT_TRUE(Mle3dAnimationRegistry::getAnimation(NULL, 0u) == NULL);
    EXPECT_TRUE(Mle3dAnimationRegistry::getAnimation(NULL, (char *)"walk") == NULL);
    EXPECT_TRUE(Mle3dAnimation::getSequence(NULL, 0u) == NULL);
    EXPECT_TRUE(Mle3dAnimation::getSequence(NULL, (char *)"hip") == NULL);
    EXPECT_TRUE(Mle3dAnimation::getSequenceList(NULL) == NULL);
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry(twoAnimations())));
    ASSERT_TRUE(registry != NULL);
    EXPECT_TRUE(Mle3dAnimationRegistry::getAnimation(registry, (char *)NULL) == NULL);
    mlFree(registry);
}

/*** Files that are not registries ***/

TEST(AnimationReadTest, NoFileNameOrAFileThatIsNotThereGivesNull)
{
    EXPECT_TRUE(Mle3dAnimationRegistry::read(NULL) == NULL);
    EXPECT_TRUE(readFile(::testing::TempDir() + "mlert_no_such_anim.reg") == NULL);
    EXPECT_TRUE(readFile(writeFile("mlert_anim_empty.reg", "", 0)) == NULL);
}

TEST(AnimationReadTest, AFileWithAnotherMagicNumberGivesNull)
{
    std::vector<char> bytes = makeRegistry(twoAnimations());
#if defined(_WIN32)
    // The magic number is a long, 4 bytes on Windows: only "MLEa" of it can be
    // checked there.
    memcpy(&bytes[0], "MLFa9", 5);
#else
    memcpy(&bytes[0], "MLEa9", 5);
#endif
    EXPECT_TRUE(readFile(writeRegistry(bytes)) == NULL);
}

// The file is shorter than the header of a registry.
TEST(AnimationReadTest, AFileShorterThanAHeaderGivesNull)
{
    std::vector<char> bytes = makeRegistry(twoAnimations());
    bytes.resize(8);
    EXPECT_TRUE(readFile(writeRegistry(bytes)) == NULL);
}

// The table of offsets is longer than the file.
TEST(AnimationReadTest, MoreAnimationsThanTheFileHoldsGivesNull)
{
    std::vector<char> bytes = makeRegistry(twoAnimations());
    ((Mle3dAnimationRegistry *)&bytes[0])->m_numAnimations = 1000000;
    EXPECT_TRUE(readFile(writeRegistry(bytes)) == NULL);
}

TEST(AnimationReadTest, AnAnimationOutsideTheFileGivesNull)
{
    std::vector<char> bytes = makeRegistry(twoAnimations());
    ((Mle3dAnimationRegistry *)&bytes[0])->m_animationOffset[1] = bytes.size() - 8;
    EXPECT_TRUE(readFile(writeRegistry(bytes)) == NULL);
}

// The sequences of the last animation are cut off.
TEST(AnimationReadTest, ATruncatedFileGivesNull)
{
    std::vector<char> bytes = makeRegistry(twoAnimations());
    bytes.resize(bytes.size() - 16);
    EXPECT_TRUE(readFile(writeRegistry(bytes)) == NULL);
}

TEST(AnimationReadTest, MoreSequencesThanTheFileHoldsGivesNull)
{
    std::vector<char> bytes = makeRegistry(twoAnimations());
    Mle3dAnimationRegistry *registry = (Mle3dAnimationRegistry *)&bytes[0];
    ((Mle3dAnimation *)&bytes[registry->m_animationOffset[0]])->m_numSequences = 1000000;
    EXPECT_TRUE(readFile(writeRegistry(bytes)) == NULL);
}

TEST(AnimationReadTest, ReadingAgainAndAgainGivesBackWhatWasMade)
{
    std::string path = writeRegistry(makeRegistry(twoAnimations()));
    std::string bad = writeFile("mlert_anim_bad.reg", "MLEa9 not a registry", 20);
    mlFree(readFile(path));
    size_t before = heapBytesInUse();
    for (int i = 0; i < 200; i++)
    {
        mlFree(readFile(path));
        readFile(bad);
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

#if defined(MLE_DEBUG)
TEST(AnimationTest, ARegistryIsPrinted)
{
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry(twoAnimations())));
    ASSERT_TRUE(registry != NULL);
    FILE *out = tmpfile();
    Mle3dAnimationRegistry::print(registry, out);
    rewind(out);
    char text[4096];
    size_t n = fread(text, 1, sizeof(text) - 1, out);
    text[n] = 0;
    fclose(out);
    EXPECT_TRUE(strstr(text, "Registry name=registry") != NULL);
    EXPECT_TRUE(strstr(text, "Animation name=wave") != NULL);
    EXPECT_TRUE(strstr(text, "Name=knee") != NULL);
    mlFree(registry);
}

namespace {
// The text that print writes.
std::string printed(Mle3dAnimationRegistry *registry)
{
    FILE *out = tmpfile();
    Mle3dAnimationRegistry::print(registry, out);
    rewind(out);
    std::string text;
    char buffer[1024];
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), out)) > 0)
        text.append(buffer, n);
    fclose(out);
    return text;
}

size_t count(const std::string &text, const char *what)
{
    size_t n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        n++;
    return n;
}
}

// A sequence of one frame is printed with its one frame (the second frame,
// past the end of the registry, was printed too).
TEST(AnimationTest, ASequenceOfOneFrameIsPrintedWithOneFrame)
{
    AnimationSpec still = { "still", 1, { { "pose", 0 } } };
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry({ still })));
    ASSERT_TRUE(registry != NULL);
    std::string text = printed(registry);
    EXPECT_EQ(1u, count(text, "=="));
    EXPECT_NE(std::string::npos, text.find("Name=pose"));
    mlFree(registry);
}

// A sequence of more frames is printed with its first two frames.
TEST(AnimationTest, ASequenceOfMoreFramesIsPrintedWithTwoFrames)
{
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry(twoAnimations())));
    ASSERT_TRUE(registry != NULL);
    std::string text = printed(registry);
    // Three sequences (hip, knee, arm), two frames each.
    EXPECT_EQ(6u, count(text, "=="));
    mlFree(registry);
}

// A sequence that is printed by itself prints its first frame.
TEST(AnimationTest, ASequenceByItselfIsPrintedWithItsFirstFrame)
{
    Mle3dAnimationRegistry *registry = readFile(writeRegistry(makeRegistry(twoAnimations())));
    ASSERT_TRUE(registry != NULL);
    Mle3dSequence *hip = Mle3dAnimation::getSequence(
        Mle3dAnimationRegistry::getAnimation(registry, 0u), 0u);
    FILE *out = tmpfile();
    Mle3dSequence::print(hip, out);
    long size = ftell(out);
    rewind(out);
    std::string text(size, 0);
    EXPECT_EQ((size_t)size, fread(&text[0], 1, size, out));
    fclose(out);
    EXPECT_EQ(1u, count(text, "=="));
    EXPECT_NE(std::string::npos, text.find("Name=hip"));
    mlFree(registry);
}
#endif /* MLE_DEBUG */
