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
#include <string>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/3dchar.h"

#include "fixtures.h"

// A character registry file is text: the magic word, the name of the
// registry and the number of characters; for each character its name and
// number of snippets; for each snippet its name, start and end frames and
// number of transitions; for each transition its name, event, the index and
// name of the target snippet, and the from and to frames.

namespace {

const char *kRegistry =
    "FWc1 people 2\n"
    "  hero 2\n"
    "    idle 0 10 2\n"
    "      toWalk walk 1 walk 10 11\n"
    "      toIdle rest 0 idle 10 0\n"
    "    walk 11 20 0\n"
    "  villain 0\n";

std::string writeFile(const std::string &name, const char *text)
{
    // Each test is a process of its own, and they run at the same time.
    std::string path = ::testing::TempDir() + std::to_string(getpid()) + "_" + name;
    FILE *f = fopen(path.c_str(), "w");
    fputs(text, f);
    fclose(f);
    return path;
}

Mle3dCharacterRegistry *readText(const char *text)
{
    std::string path = writeFile("mlert_char.reg", text);
    return Mle3dCharacterRegistry::read((char *)path.c_str());
}

// There is no function that deletes a registry: what read() made is deleted
// here.
void deleteRegistry(Mle3dCharacterRegistry *registry)
{
    if (registry == NULL)
        return;
    for (unsigned long i = 0; i < registry->m_numCharacters; i++)
    {
        Mle3dCharacter *character = registry->m_character[i];
        for (unsigned long j = 0; j < character->m_numSnippets; j++)
        {
            Mle3dSnippet *snippet = character->m_snippet[j];
            for (unsigned long k = 0; k < snippet->m_numTransitions; k++)
                delete snippet->m_transition[k];
            delete [] snippet->m_transition;
            delete snippet;
        }
        delete [] character->m_snippet;
        delete character;
    }
    delete [] registry->m_character;
    delete registry;
}

}

TEST(CharacterTest, TheCharactersAreFoundByIndexAndByName)
{
    Mle3dCharacterRegistry *registry = readText(kRegistry);
    ASSERT_TRUE(registry != NULL);
    EXPECT_STREQ("people", registry->m_name);
    ASSERT_EQ(2u, registry->m_numCharacters);
    Mle3dCharacter *hero = Mle3dCharacterRegistry::getCharacter(registry, 0u);
    Mle3dCharacter *villain = Mle3dCharacterRegistry::getCharacter(registry, 1u);
    ASSERT_TRUE(hero && villain);
    EXPECT_STREQ("hero", hero->m_name);
    EXPECT_STREQ("villain", villain->m_name);
    EXPECT_EQ(0u, villain->m_numSnippets);
    EXPECT_EQ(hero, Mle3dCharacterRegistry::getCharacter(registry, (char *)"hero"));
    EXPECT_EQ(villain, Mle3dCharacterRegistry::getCharacter(registry, (char *)"villain"));
    EXPECT_TRUE(Mle3dCharacterRegistry::getCharacter(registry, 2u) == NULL);
    EXPECT_TRUE(Mle3dCharacterRegistry::getCharacter(registry, (char *)"nobody") == NULL);
    deleteRegistry(registry);
}

// The accessors use what read() made (they used offsets that read() does not
// set).
TEST(CharacterTest, TheSnippetsAndTransitionsAreFoundByIndexAndByName)
{
    Mle3dCharacterRegistry *registry = readText(kRegistry);
    ASSERT_TRUE(registry != NULL);
    Mle3dCharacter *hero = Mle3dCharacterRegistry::getCharacter(registry, (char *)"hero");
    ASSERT_TRUE(hero != NULL);
    ASSERT_EQ(2u, hero->m_numSnippets);
    Mle3dSnippet *idle = Mle3dCharacter::getSnippet(hero, 0u);
    Mle3dSnippet *walk = Mle3dCharacter::getSnippet(hero, 1u);
    ASSERT_TRUE(idle && walk);
    EXPECT_STREQ("idle", idle->m_name);
    EXPECT_EQ(0, idle->m_startFrame);
    EXPECT_EQ(10, idle->m_endFrame);
    EXPECT_STREQ("walk", walk->m_name);
    EXPECT_EQ(11, walk->m_startFrame);
    EXPECT_EQ(20, walk->m_endFrame);
    EXPECT_EQ(walk, Mle3dCharacter::getSnippet(hero, (char *)"walk"));
    EXPECT_TRUE(Mle3dCharacter::getSnippet(hero, 2u) == NULL);
    EXPECT_TRUE(Mle3dCharacter::getSnippet(hero, (char *)"run") == NULL);

    ASSERT_EQ(2u, idle->m_numTransitions);
    Mle3dTransition *toWalk = Mle3dSnippet::getTransition(idle, 0u);
    ASSERT_TRUE(toWalk != NULL);
    EXPECT_STREQ("toWalk", toWalk->m_name);
    EXPECT_STREQ("walk", toWalk->m_event);
    EXPECT_EQ(1, toWalk->m_targetIndex);
    EXPECT_STREQ("walk", toWalk->m_targetName);
    EXPECT_EQ(10, toWalk->m_fromFrame);
    EXPECT_EQ(11, toWalk->m_toFrame);
    Mle3dTransition *toIdle = Mle3dSnippet::getTransition(idle, (char *)"toIdle");
    ASSERT_TRUE(toIdle != NULL);
    EXPECT_STREQ("rest", toIdle->m_event);
    EXPECT_EQ(Mle3dSnippet::getTransition(idle, 1u), toIdle);
    EXPECT_TRUE(Mle3dSnippet::getTransition(idle, 2u) == NULL);
    EXPECT_TRUE(Mle3dSnippet::getTransition(walk, 0u) == NULL);
    deleteRegistry(registry);
}

TEST(CharacterTest, TheListsHaveEveryItem)
{
    Mle3dCharacterRegistry *registry = readText(kRegistry);
    ASSERT_TRUE(registry != NULL);
    Mle3dCharacter *hero = Mle3dCharacterRegistry::getCharacter(registry, 0u);
    Mle3dSnippet **snippets = Mle3dCharacter::getSnippetList(hero);
    ASSERT_TRUE(snippets != NULL);
    EXPECT_STREQ("idle", snippets[0]->m_name);
    EXPECT_STREQ("walk", snippets[1]->m_name);
    Mle3dTransition **transitions = Mle3dSnippet::getTransitionList(snippets[0]);
    ASSERT_TRUE(transitions != NULL);
    EXPECT_STREQ("toWalk", transitions[0]->m_name);
    EXPECT_STREQ("toIdle", transitions[1]->m_name);
    delete [] transitions;
    delete [] snippets;
    deleteRegistry(registry);
}

TEST(CharacterTest, NoRegistryOrNoNameGivesNull)
{
    EXPECT_TRUE(Mle3dCharacterRegistry::getCharacter(NULL, 0u) == NULL);
    EXPECT_TRUE(Mle3dCharacterRegistry::getCharacter(NULL, (char *)"hero") == NULL);
    EXPECT_TRUE(Mle3dCharacter::getSnippet(NULL, 0u) == NULL);
    EXPECT_TRUE(Mle3dCharacter::getSnippet(NULL, (char *)"idle") == NULL);
    EXPECT_TRUE(Mle3dSnippet::getTransition(NULL, 0u) == NULL);
    EXPECT_TRUE(Mle3dSnippet::getTransition(NULL, (char *)"toWalk") == NULL);
    EXPECT_TRUE(Mle3dCharacter::getSnippetList(NULL) == NULL);
    EXPECT_TRUE(Mle3dSnippet::getTransitionList(NULL) == NULL);
    Mle3dCharacterRegistry *registry = readText(kRegistry);
    ASSERT_TRUE(registry != NULL);
    EXPECT_TRUE(Mle3dCharacterRegistry::getCharacter(registry, (char *)NULL) == NULL);
    deleteRegistry(registry);
}

/*** Files that are not registries ***/

TEST(CharacterReadTest, NoFileNameOrAFileThatIsNotThereGivesNull)
{
    EXPECT_TRUE(Mle3dCharacterRegistry::read(NULL) == NULL);
    std::string missing = ::testing::TempDir() + "mlert_no_such_char.reg";
    EXPECT_TRUE(Mle3dCharacterRegistry::read((char *)missing.c_str()) == NULL);
    EXPECT_TRUE(readText("") == NULL);
}

TEST(CharacterReadTest, AFileWithAnotherMagicWordGivesNull)
{
    EXPECT_TRUE(readText("FWc2 people 0\n") == NULL);
}

// The text ends before the registry does: what was made is given back.
TEST(CharacterReadTest, ATruncatedFileGivesNull)
{
    std::string text(kRegistry);
    for (size_t cut = 5; cut < text.size() - 4; cut += 7)
        EXPECT_TRUE(readText(text.substr(0, cut).c_str()) == NULL) << cut;
}

TEST(CharacterReadTest, ACountThatIsNotANumberGivesNull)
{
    EXPECT_TRUE(readText("FWc1 people many\n") == NULL);
    EXPECT_TRUE(readText("FWc1 people 1 hero x\n") == NULL);
}

// A negative count, or one larger than the file can hold, is not used to
// make an array.
TEST(CharacterReadTest, ACountThatTheFileCannotHoldGivesNull)
{
    EXPECT_TRUE(readText("FWc1 people -1\n") == NULL);
    EXPECT_TRUE(readText("FWc1 people 100000000000\n") == NULL);
    EXPECT_TRUE(readText("FWc1 people 1 hero 1 idle 0 10 4000000000\n") == NULL);
}

// A name is at most 31 characters: a longer one is not written past the end
// of the name (the rest of it is not a number, so the file is not read).
TEST(CharacterReadTest, ANameThatIsTooLongIsNotWrittenPastTheName)
{
    EXPECT_TRUE(readText("FWc1 aRegistryNameThatIsMuchLongerThanThirtyTwoCharacters 0\n") == NULL);
    // A name of 31 characters is read whole.
    Mle3dCharacterRegistry *registry =
        readText("FWc1 abcdefghijklmnopqrstuvwxyz01234 0\n");
    ASSERT_TRUE(registry != NULL);
    EXPECT_STREQ("abcdefghijklmnopqrstuvwxyz01234", registry->m_name);
    deleteRegistry(registry);
}

TEST(CharacterReadTest, ReadingAgainAndAgainGivesBackWhatWasMade)
{
    deleteRegistry(readText(kRegistry));
    size_t before = heapBytesInUse();
    for (int i = 0; i < 200; i++)
    {
        deleteRegistry(readText(kRegistry));
        readText("FWc1 people 2 hero 1 idle 0 10 1 toWalk");
    }
    EXPECT_LT(heapGrowthSince(before), kHeapNoise);
}

#if defined(MLE_DEBUG)
TEST(CharacterTest, ARegistryIsPrinted)
{
    Mle3dCharacterRegistry *registry = readText(kRegistry);
    ASSERT_TRUE(registry != NULL);
    FILE *out = tmpfile();
    Mle3dCharacterRegistry::print(registry, out);
    rewind(out);
    char text[4096];
    size_t n = fread(text, 1, sizeof(text) - 1, out);
    text[n] = 0;
    fclose(out);
    EXPECT_TRUE(strstr(text, "Registry name=people") != NULL);
    EXPECT_TRUE(strstr(text, "Character name=villain") != NULL);
    EXPECT_TRUE(strstr(text, "Name=toIdle") != NULL);
    deleteRegistry(registry);
}
#endif /* MLE_DEBUG */
