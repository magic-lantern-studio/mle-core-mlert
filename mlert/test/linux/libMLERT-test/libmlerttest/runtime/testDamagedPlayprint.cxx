// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2026 Wizzer Works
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
// COPYRIGHT_END

// Tests of the loader of the playprint with damaged playprints: every
// truncation of the golden playprint, and a changed byte at each position. A
// child process loads each one as a title does (mlLoadPlayprint, then
// mlLoadBootScene). The loader must load it or reject it (return NULL): it
// must not crash, hang or allocate without bound.

// Include system header files.
#include <stdio.h>
#include <unistd.h>
#include <sys/resource.h>
#include <map>
#include <set>
#include <string>
#include <vector>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleLoad.h"
#include "mle/MleScene.h"
#include "mle/MleSet.h"
#include "mle/MleTables.h"
#include "mle/ppinput.h"
#include "mle/playprnt.h"

#include "fixtures.h"

#if defined(_WIN32)
#define MLERT_NULL_DEVICE "NUL"
#else
#define MLERT_NULL_DEVICE "/dev/null"
#endif

namespace {

// The file that the child loads (runInChild takes a function with no
// arguments).
std::string g_damagedPath;

// How the child ends when the loader rejected the playprint (a sanitizer that
// finds an error ends it with 1).
const int kRejected = 10;

// Loads the playprint and its boot scene. Exits with 0 if they were loaded and
// kRejected if the loader rejected the playprint.
void loadDamaged()
{
#if !defined(__SANITIZE_ADDRESS__)
    // An allocation without bound fails (AddressSanitizer reserves more
    // address space than this, and reports such an allocation itself).
    struct rlimit memory = { 1u << 30, 1u << 30 };
    setrlimit(RLIMIT_AS, &memory);
#endif
    // The chunk parser traces the opcodes on stdout.
    if (freopen(MLERT_NULL_DEVICE, "w", stdout) == NULL)
        _exit(3);
    MleDppInput *dpp = mlLoadPlayprint(g_damagedPath.c_str(), MLE_DPP_FINDPPLE);
    if (dpp == NULL)
        _exit(kRejected);
    g_theTitle->m_dpp = dpp;
    MleScene *scene = mlLoadBootScene();
    if (scene == NULL)
        _exit(kRejected);
    delete scene;
    g_theTitle->m_dpp = NULL;
    mlUnloadPlayprint(dpp);
    _exit(0);
}

// The changes of a byte that are known to crash the loader ("offset=value"),
// because the loader cannot check what they change:
//  - 87, 96, 128, 163 and 193 give a property of another kind the value (a
//    string or a value to an array: the playprint does not have the type of
//    a property, nor does the title's table of properties, so the setter of
//    the property reads a value of another type);
//  - 145 sets the array "age" a second time, with fewer elements, and
//    MleArray::resize (mle-core-util) cannot make an array smaller (it throws
//    std::bad_array_new_length);
//  - in Release, the others change an index into a table of the title (of
//    the classes of the actors, roles, sets, groups and scenes, or of the
//    properties), and the lengths of the tables are only defined in Debug.
const std::set<std::string> kKnownCrashes = {
    "87=0", "96=0", "128=0", "163=0", "193=0", "145=0",
#if !defined(MLE_DEBUG)
    "80=255", "81=255", "81=128", "81=127", "82=255", "82=128", "82=127",
    "83=127", "86=127", "87=127", "88=0", "88=127", "96=127", "128=127",
    "129=0", "129=127", "145=127", "146=0", "146=127", "162=127", "163=0",
    "163=127", "172=0", "186=255", "187=255", "187=128", "187=127",
    "188=255", "188=128", "188=127", "189=127", "192=127", "193=0", "193=127",
    "194=0", "194=127", "214=0", "214=127", "226=127", "246=255", "247=255",
    "247=128", "247=127", "248=255", "248=128", "248=127", "249=127",
#if defined(_WIN32)
    // The same kind of change: out of a table, these read memory that is not
    // there on Windows.
    "109=127", "171=127", "203=127",
#endif
#endif
};

// Is a crash of this change of a byte known?
bool isKnownCrash(size_t at, int value, const std::string &how)
{
    const std::string offset = std::to_string(at) + "=";
    if (kKnownCrashes.count(offset + std::to_string(value)) != 0)
        return true;
#if defined(_WIN32) && !defined(MLE_DEBUG)
    // What is past the end of a table depends on how the compiler laid out the
    // program, so which values of an index byte crash differs between builds:
    // any value of a byte with a known crash may read memory that is not there.
    auto known = kKnownCrashes.lower_bound(offset);
    if (how == "signal " + std::to_string(SIGSEGV) && known != kKnownCrashes.end()
        && known->compare(0, offset.size(), offset) == 0)
        return true;
#endif
    return false;
}

// "12: signal 11", "30: signal 14" -> a count of each kind and the first few.
std::string summarize(const std::vector<std::string> &failures)
{
    std::map<std::string, int> kinds;
    for (const std::string &f : failures)
        kinds[f.substr(f.find(": ") + 2)]++;
    std::string text;
    for (auto &k : kinds)
        text += k.first + " x" + std::to_string(k.second) + "; ";
    text += "first:";
    for (size_t i = 0; i < failures.size() && i < 8; i++)
        text += " [" + failures[i] + "]";
    return text;
}

class DamagedPlayprintTest : public DirectorTest
{
  protected:
    virtual void SetUp()
    {
        DirectorTest::SetUp();
        g_damagedPath = ::testing::TempDir() + std::to_string(getpid()) + "_damaged.dpp";
        FILE *in = fopen(MLERT_TITLE_DIR "/playprint-l.dpp", "rb");
        ASSERT_TRUE(in != NULL);
        int c;
        while ((c = fgetc(in)) != EOF)
            m_good.push_back((unsigned char)c);
        fclose(in);
        ASSERT_FALSE(m_good.empty());
    }

    virtual void TearDown()
    {
        unlink(g_damagedPath.c_str());
        DirectorTest::TearDown();
    }

    // Loads the bytes in a child. Returns how the child ended if it did not
    // load or reject them (or did not reject them and mustFail), and an empty
    // string if it did.
    std::string tryBytes(const std::vector<unsigned char> &bytes, bool mustFail = false)
    {
#if defined(_WIN32)
        // In the child of one call, the files of the calls before it are not
        // written (see testSupportWin32.cxx).
        if (childSkipsNextCall())
        {
            runInChild(loadDamaged, 2);
            return "";
        }
#endif
        FILE *out = fopen(g_damagedPath.c_str(), "wb");
        if (out == NULL)
            return "cannot write";
        if (! bytes.empty() && fwrite(&bytes[0], bytes.size(), 1, out) != 1)
        {
            fclose(out);
            return "cannot write";
        }
        fclose(out);
        // A good playprint loads in milliseconds.
        ChildResult r = runInChild(loadDamaged, 2);
        if (! r.exited)
            return r.signal == SIGALRM ? "hang" : "signal " + std::to_string(r.signal);
        if (r.code != 0 && r.code != kRejected)
            return "exit " + std::to_string(r.code);
        if (mustFail && r.code != kRejected)
            return "not rejected";
        return "";
    }

    std::vector<unsigned char> m_good;
};

}

TEST_F(DamagedPlayprintTest, TheGoldenPlayprintIsLoaded)
{
    ChildResult r;
    FILE *out = fopen(g_damagedPath.c_str(), "wb");
    ASSERT_TRUE(out != NULL);
    ASSERT_EQ(1u, fwrite(&m_good[0], m_good.size(), 1, out));
    fclose(out);
    r = runInChild(loadDamaged);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(0, r.code);
}

TEST_F(DamagedPlayprintTest, AMissingPlayprintIsRejected)
{
    g_damagedPath = ::testing::TempDir() + std::to_string(getpid()) + "_missing.dpp";
    unlink(g_damagedPath.c_str());
    ChildResult r = runInChild(loadDamaged);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(kRejected, r.code);
}

TEST_F(DamagedPlayprintTest, EveryTruncationIsRejected)
{
    std::vector<std::string> failures;
    for (size_t n = 0; n < m_good.size(); n++)
    {
        std::vector<unsigned char> cut(m_good.begin(), m_good.begin() + n);
        std::string how = tryBytes(cut, true);
        if (! how.empty())
            failures.push_back(std::to_string(n) + ": " + how);
    }
    EXPECT_TRUE(failures.empty()) << failures.size() << " of " << m_good.size()
        << " lengths: " << summarize(failures);
}

// A changed byte that is not one of the known crashes is loaded or rejected.
TEST_F(DamagedPlayprintTest, EveryChangedByteIsLoadedOrRejected)
{
    std::vector<std::string> failures;
    for (size_t at = 0; at < m_good.size(); at++)
    {
        for (unsigned char value : { 0x00, 0xff, 0x80, 0x7f })
        {
            if (m_good[at] == value)
                continue;
            std::vector<unsigned char> bad = m_good;
            bad[at] = value;
            std::string how = tryBytes(bad);
            if (! how.empty() && ! isKnownCrash(at, value, how))
                failures.push_back(std::to_string(at) + "=" + std::to_string(value) + ": " + how);
        }
    }
    EXPECT_TRUE(failures.empty()) << failures.size() << " failures: " << summarize(failures);
}
