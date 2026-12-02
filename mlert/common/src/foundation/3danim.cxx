/** @defgroup MleFoundation Magic Lantern Runtime Engine Foundation Library API */

/**
 * @file 3danim.cxx
 * @ingroup MleFoundation
 *
 * This file implements 3D animation registry structures.
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2015-2025 Wizzer Works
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
//  For information concerning this source code, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

// Include system header files.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <fcntl.h>
#include <sys/stat.h>

#ifdef _WINDOWS
#include <io.h>
#else /* ! _WINDOWS */
#include <unistd.h>
#endif 

// Include Magic Lantern header files.
#include "mle/mlMalloc.h"
#include "mle/mlFileio.h"
#include "mle/3danim.h"


Mle3dSequence* Mle3dAnimation::getSequence(Mle3dAnimation* animation, unsigned int index)
{
    if (animation && index < animation->m_numSequences)
        return((Mle3dSequence*)(((char*)animation)
            +MLE_NAME_LENGTH
            +sizeof(animation->m_numSequences)
            +sizeof(animation->m_numFrames)
            +index*(sizeof(Mle3dSequence)
            +(animation->m_numFrames-1)*sizeof(MlTransform))));
    else
        return NULL;

}


Mle3dSequence* Mle3dAnimation::getSequence(Mle3dAnimation* animation, char* nameSearch)
{
    Mle3dSequence* result = NULL;
    Mle3dSequence* temp;

    if (animation && nameSearch && strlen(nameSearch))
        for (unsigned int i = 0; i < animation->m_numSequences; i++)
        { 
            temp = Mle3dAnimation::getSequence(animation,i);
            if (temp && !strcmp(temp->m_name,nameSearch))
            {
				result = temp;
                i = animation->m_numSequences;
            }
        }

    return result;
}


Mle3dSequence** Mle3dAnimation::getSequenceList(Mle3dAnimation* animation)
{
    Mle3dSequence** sequenceList = NULL;
  
    if (animation)
    {
		sequenceList = new Mle3dSequence*[animation->m_numSequences];
        for (unsigned int i = 0; i < animation->m_numSequences; i++)
            sequenceList[i] = Mle3dAnimation::getSequence(animation,i);
    }
    return sequenceList;
}


Mle3dAnimation* Mle3dAnimationRegistry::getAnimation(Mle3dAnimationRegistry* registry, 
    unsigned int index)
{
    if (registry && index<registry->m_numAnimations)
        return((Mle3dAnimation*)(((char*)registry)+registry->m_animationOffset[index]));
    else 
        return NULL;
};


Mle3dAnimation* Mle3dAnimationRegistry::getAnimation(Mle3dAnimationRegistry* registry, 
                                                   char* nameSearch)
{
    Mle3dAnimation* result = NULL;
    Mle3dAnimation* temp;

    if (registry == NULL || nameSearch == NULL)
        return NULL;
    for (unsigned int i = 0; i < registry->m_numAnimations; i++)
	{
	    temp = Mle3dAnimationRegistry::getAnimation(registry,i);
        if (strcmp(temp->m_name,nameSearch) == 0)
		{
	        result = temp;
	        break;
		}
    }
    
    return result;
}


// The size of the header of a registry that has the given number of
// animations, and of a sequence that has the given number of frames (the
// layout that getAnimation and getSequence use).
static size_t _mlRegistrySize(unsigned long numAnimations)
{
    return sizeof(Mle3dAnimationRegistry)
        + (numAnimations - 1) * sizeof(unsigned long);
}

static size_t _mlSequenceSize(unsigned long numFrames)
{
    return sizeof(Mle3dSequence) + (numFrames - 1) * sizeof(MlTransform);
}

// Checks a registry that was read from a file of the given size: the magic
// number, and that every animation and every sequence is in the file. A
// registry that is not is reported, and is not used.
static int _mlCheckAnimationRegistry(Mle3dAnimationRegistry* registry,
    size_t filesize, const char* filename)
{
    // First-pass check to make sure file has magic number for animation
    // registry. The magic number is a string: it is compared as one (the
    // number has the size of a long, which is not the size of the string).
#ifdef _WINDOWS
    const char* magic = MLE_3D_ANIM_MAGIC_LITTLE_ENDIAN;
#else
    const char* magic = MLE_3D_ANIM_MAGIC;
#endif
    size_t magicSize = strlen(magic) + 1;
    if (magicSize > sizeof(registry->m_magicNumber))
        magicSize = sizeof(registry->m_magicNumber);
    if (filesize < sizeof(Mle3dAnimationRegistry) ||
        memcmp(&registry->m_magicNumber,magic,magicSize) != 0)
    {
        fprintf(stderr,"%s%s%s","Mle3dAnimationRegistry::Error--file ",filename,
            " is not a Magic Lantern animation registry.\n");
        return 0;
    }

    // Second-pass check to see if animation information in file is possibly
    // invalid: the table of offsets, each animation and its sequences must be
    // in the file.
    if (registry->m_numAnimations == 0 ||
        registry->m_numAnimations > filesize / sizeof(unsigned long) ||
        _mlRegistrySize(registry->m_numAnimations) > filesize)
        return 0;
    for (unsigned long i = 0; i < registry->m_numAnimations; i++)
    {
        unsigned long offset = registry->m_animationOffset[i];
        if (offset < _mlRegistrySize(registry->m_numAnimations) ||
            offset > filesize - sizeof(Mle3dAnimation))
            return 0;
        Mle3dAnimation* animation = (Mle3dAnimation*)(((char*)registry) + offset);
        if (animation->m_numFrames == 0 ||
            animation->m_numFrames > filesize / sizeof(MlTransform))
            return 0;
        // The sequences follow the name and the two counts.
        size_t first = offset + MLE_NAME_LENGTH
            + sizeof(animation->m_numSequences) + sizeof(animation->m_numFrames);
        if (animation->m_numSequences > (filesize - first) / _mlSequenceSize(animation->m_numFrames))
            return 0;
    }
    return 1;
}

Mle3dAnimationRegistry* Mle3dAnimationRegistry::read(char* filename)
{
	Mle3dAnimationRegistry* registry = NULL;
  
    if (filename)
	{
        unsigned int filesize = 0;
        int statcheck = mlOpen(filename,O_RDONLY);
        if (statcheck >= 0)
		{
	        struct stat status;
	        fstat(statcheck,&status);
	        filesize = status.st_size;
	        mlClose(statcheck);
	  
			if (filesize)
			{
				FILE* in = mlFOpen(filename,"rb");
				if (in != NULL)
				{
					registry = (Mle3dAnimationRegistry*)mlMalloc(filesize);
					if (mlFRead(registry,filesize,1,in) != 1)
					{
						mlFree(registry);
						registry = NULL;
					}
					mlFClose(in);

					if (registry && ! _mlCheckAnimationRegistry(registry,filesize,filename))
					{
						mlFree(registry);
						registry = NULL;
					}
				}
			}

	        if (! registry)
	            fprintf(stderr,"Mle3dAnimationRegistry::Error--Could not load animation from file %s.\n",filename);
		}
        else
	        fprintf(stderr,"Mle3dAnimationRegistry::Error--Could not find animation registry file %s.\n",filename);
	}
    else
        fprintf(stderr,"Mle3dAnimationRegistry::Error--No filename given for animation registry.\n");
  
    return registry;
}


#if defined(MLE_DEBUG)

void Mle3dSequence::printTransform(MlTransform t, FILE* out)
{
    if (!out) out = stdout;
    fprintf(out,"\t\t%10.4f %10.4f %10.4f\n", t[0][0], t[0][1], t[0][2]);
    fprintf(out,"\t\t%10.4f %10.4f %10.4f\n", t[1][0], t[1][1], t[1][2]);
    fprintf(out,"\t\t%10.4f %10.4f %10.4f\n", t[2][0], t[2][1], t[2][2]);
    fprintf(out,"\t\t%10.4f %10.4f %10.4f\n", t[3][0], t[3][1], t[3][2]);
}


void Mle3dSequence::print(Mle3dSequence* sequence, FILE* out, unsigned long numFrames)
{
    if (!out) out = stdout;
    if (sequence)
    { 
	    fprintf(out,"Name=%s\n",sequence->m_name);
	    fprintf(out,"            parent=%lu\n",sequence->m_parent);
	    fprintf(out,"            startFrame=%d\n",sequence->m_startFrame);
	    fprintf(out,"            type=%d\n",sequence->m_type);
	    fprintf(out,"            First Transform:\n");
        // The second frame is printed only when the sequence has one.
        for (unsigned long f = 0; f < numFrames && f < 2; f++)
        {
            Mle3dSequence::printTransform(sequence->m_frame[f],out);
            fprintf(out,"==\n");
        }
	}
}


void Mle3dAnimation::print(Mle3dAnimation* animation, FILE* out)
{ 
    if (!out) out = stdout;
    if (animation)
	{
        fprintf(out,"Animation name=%s\n",animation->m_name);
        fprintf(out,"Number of Sequences: %lu\n",animation->m_numSequences);
        fprintf(out,"Number of Frames: %lu\n",animation->m_numFrames);
     
        Mle3dSequence* sequence;
        for (unsigned int i=0;i<animation->m_numSequences;i++)
		{ 
            sequence = Mle3dAnimation::getSequence(animation,i);
            fprintf(out,"Sequence %d:\n",i);
            Mle3dSequence::print(sequence,out,animation->m_numFrames);
        }
	}
}


void Mle3dAnimationRegistry::print(Mle3dAnimationRegistry* registry, FILE* out)
{
    if (!out) out = stdout;
    if (registry)
    {
		fprintf(out,"Registry name=%s\n",registry->m_name);
        fprintf(out,"Number of Animations=%lu\n",registry->m_numAnimations);
        for (unsigned int i = 0; i < registry->m_numAnimations; i++)
            Mle3dAnimation::print(Mle3dAnimationRegistry::getAnimation(registry,i),out);
	}
}

#endif /* MLE_DEBUG */
