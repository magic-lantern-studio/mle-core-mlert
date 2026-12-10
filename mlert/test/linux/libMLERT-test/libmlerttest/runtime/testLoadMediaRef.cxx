/**
 * @file testLoadMediaRef.cxx
 * @ingroup MleFoundation
 *
 * Tests of the loading of a media reference from a Digital Playprint.
 */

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
//
// COPYRIGHT_END

#include <string.h>

// Include Google Test header files.
#include "gtest/gtest.h"

// Include Magic Lantern header files.
#include "mle/MleLoad.h"
#include "mle/MleMediaRef.h"
#include "mle/ppinput.h"
#include "mle/playprnt.h"

#include "fixtures.h"

// The media reference class of the media playprint. The tables of the title
// (title/runtime/mltables.cxx) make it for the media reference type 0.
class TestMediaRef : public MleMediaRef
{
    MLE_MEDIAREF_HEADER(TestMediaRef);

  public:
    // The file name of the first reference, or NULL.
    const char *firstName(void)
    {
        return m_references ? getMediaRefBuffer(m_references) : NULL;
    }
};

MLE_MEDIAREF_SOURCE(TestMediaRef, MleMediaRef);

// The media playprint is the golden playprint that the DPP tools made from
// title/runtime/MediaTest.dwp (gengroup, genscene, genmedia, gentables,
// genppscript, gendpp) for the tags linux. The tools keep the file name of a
// medium as it is in the workprint (made absolute if it is relative), and the
// file need not be there. The chunks of the playprint are, by index of the
// table of contents:
//   0 group1 (empty)   1 media reference model   2 scene1

namespace {

const int kModel = 1;

class LoadMediaRefTest : public DirectorTest
{
  protected:
    virtual void SetUp()
    {
        DirectorTest::SetUp();
        m_dpp = mlLoadPlayprint(MLERT_TITLE_DIR "/media-l.dpp", MLE_DPP_FINDPPLE);
        g_theTitle->m_dpp = m_dpp;
    }

    virtual void TearDown()
    {
        g_theTitle->m_dpp = NULL;
        if (m_dpp)
            mlUnloadPlayprint(m_dpp);
        DirectorTest::TearDown();
    }

    MleDppInput *m_dpp;
};

}

// A media reference of the playprint is made by its class, with its media.
TEST_F(LoadMediaRefTest, AMediaReferenceIsLoadedWithItsMedia)
{
    ASSERT_TRUE(m_dpp != NULL);
    MleMediaRef *mediaRef = mlLoadMediaRef(kModel, NULL);
    ASSERT_TRUE(mediaRef != NULL);

    const char *name = ((TestMediaRef *)mediaRef)->firstName();
    ASSERT_TRUE(name != NULL);
    EXPECT_STREQ("/opt/MagicLantern/media/model.txt", name);
    delete mediaRef;
}

// A chunk that is not a media reference is not loaded as one.
TEST_F(LoadMediaRefTest, AChunkThatIsNotAMediaReferenceIsNotLoaded)
{
    ASSERT_TRUE(m_dpp != NULL);
    EXPECT_TRUE(mlLoadMediaRef(0, NULL) == NULL);
}
