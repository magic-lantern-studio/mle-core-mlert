/** @defgroup MleFoundation Magic Lantern Runtime Engine Foundation Library API */

/**
 * @file 3dchar.cxx
 * @ingroup MleFoundation
 *
 * This file implements 3D character registry structures.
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

#include "mle/3dchar.h"


Mle3dTransition* Mle3dSnippet::getTransition(Mle3dSnippet* snippet, unsigned int index)
{
    // The transitions are those that read() made.
    if (snippet && snippet->m_transition && index < snippet->m_numTransitions)
        return snippet->m_transition[index];
    else
        return NULL;
}


Mle3dTransition* Mle3dSnippet::getTransition(Mle3dSnippet* snippet, char* nameSearch)
{
    Mle3dTransition* result = NULL;
    Mle3dTransition* temp;

    if (snippet && nameSearch && strlen(nameSearch))
       for (unsigned int i = 0; i < snippet->m_numTransitions; i++)
       { 
           temp = Mle3dSnippet::getTransition(snippet,i);
           if (temp && !strcmp(temp->m_name,nameSearch))
           {
               result = temp;
               i = snippet->m_numTransitions;
           }
       }

    return result;
}


Mle3dTransition** Mle3dSnippet::getTransitionList(Mle3dSnippet* snippet)
{
    Mle3dTransition** transitionList=NULL;
  
    if (snippet)
    {
        transitionList=new Mle3dTransition*[snippet->m_numTransitions];
        for (unsigned int i = 0; i < snippet->m_numTransitions; i++)
            transitionList[i] = Mle3dSnippet::getTransition(snippet,i);
    }

    return transitionList;
}


Mle3dSnippet* Mle3dCharacter::getSnippet(Mle3dCharacter* character, unsigned int index)
{
    // The snippets are those that read() made.
    if (character && character->m_snippet && index<character->m_numSnippets)
        return character->m_snippet[index];
    else 
        return NULL;
};


Mle3dSnippet* Mle3dCharacter::getSnippet(Mle3dCharacter* character, char* nameSearch)
{
    Mle3dSnippet* result = NULL;
    Mle3dSnippet* temp;

    if (character && nameSearch && strlen(nameSearch))
        for (unsigned int i = 0; i < character->m_numSnippets; i++)
        { 
            temp = Mle3dCharacter::getSnippet(character,i);
            if (temp && !strcmp(temp->m_name,nameSearch))
            {
                result = temp;
                i = character->m_numSnippets;
            }
        }

    return result;
}


Mle3dSnippet** Mle3dCharacter::getSnippetList(Mle3dCharacter* character)
{
    Mle3dSnippet** snippetList = NULL;
  
    if (character)
    {
        snippetList = new Mle3dSnippet*[character->m_numSnippets];
        for (unsigned int i = 0; i < character->m_numSnippets; i++)
            snippetList[i] = Mle3dCharacter::getSnippet(character,i);
    }

    return snippetList;
}


Mle3dCharacter* Mle3dCharacterRegistry::getCharacter(Mle3dCharacterRegistry* registry, 
                                                     unsigned int index)
{
    // The characters are those that read() made.
    if (registry && registry->m_character && index<registry->m_numCharacters)
        return registry->m_character[index];
    else 
        return NULL;
};


Mle3dCharacter* Mle3dCharacterRegistry::getCharacter(Mle3dCharacterRegistry* registry, 
                                                     char* nameSearch)
{
    Mle3dCharacter* result = NULL;
    Mle3dCharacter* temp;

    if (registry == NULL || nameSearch == NULL)
        return NULL;
    
    for (unsigned int i = 0; i < registry->m_numCharacters;i++)
    {
        temp = Mle3dCharacterRegistry::getCharacter(registry,i);
            if (temp != NULL && strcmp(temp->m_name,nameSearch) == 0)
            {
                result = temp;
                break;
            }
    }
    
    return result;
}


#ifdef BINARY_REGISTRY
Mle3dCharacterRegistry* Mle3dCharacterRegistry::read(char* filename)
{
    Mle3dCharacterRegistry* registry = NULL;
  
    if (filename)
    {
        unsigned int filesize = 0;
        int statcheck = open(filename,O_RDONLY);
        if (statcheck >= 0)
        {
            struct stat status;
            fstat(statcheck,&status);
            filesize = status.st_size;
            close(statcheck);
      
            if (filesize)
            {
                FILE* in = fopen(filename,"rb");
                if (in != NULL)
                {
                    registry = (Mle3dCharacterRegistry*)malloc(filesize);
                    if (fread(registry,filesize,1,in) == 0)
                    {
                        registry = NULL;
                    }
                    fclose(in);
              
                    if (registry)
                    {
                        // First-pass check to make sure file has magic number for character registry
                        char* magic = MLE_3D_CHAR_MAGIC;
                        unsigned long* check = (unsigned long*)magic;
                        if (*check != registry->magicNumber)
                        {
                            fprintf(stderr,"%s%s%s","Mle3dCharacterRegistry::Error--file ",filename,
                                " is not a Magic Lantern character registry.\n");
                            delete [] registry;
                            registry = NULL;
                        }
                    }
              
                    if (registry)
                    {
                        // Second-pass check to see if character information in file is possibly invalid
                        unsigned int check = 0;
                        for (unsigned int i = 0; i < registry->numCharacters; i++)
                            if (registry->characterOffset[i] > check)
                                check=registry->characterOffset[i];
                        if (check > filesize)
                        {
                            delete [] registry;
                            registry = NULL;
                        }
                    }
                }
            }
      
            if (! registry)
                fprintf(stderr,"Mle3dCharacterRegistry::Error--Could not load character(s) from file %s.\n",filename);
        }
        else
            fprintf(stderr,"Mle3dCharacterRegistry::Error--Could not find character registry file %s.\n",filename);
    }
    else
        fprintf(stderr,"Mle3dCharacterRegistry::Error--No filename given for character registry.\n");
  
    return registry;
}
#endif /* BINAYR_REGISTRY */


// Deletes what read() made of a registry. The counts say how many items
// the arrays have; an item that was not made yet is NULL.
static void _mlDeleteCharacterRegistry(Mle3dCharacterRegistry* registry)
{
    if (registry == NULL)
        return;
    for (unsigned long i = 0; registry->m_character && i < registry->m_numCharacters; i++)
    {
        Mle3dCharacter* character = registry->m_character[i];
        if (character == NULL)
            continue;
        for (unsigned long j = 0; character->m_snippet && j < character->m_numSnippets; j++)
        {
            Mle3dSnippet* snippet = character->m_snippet[j];
            if (snippet == NULL)
                continue;
            for (unsigned long k = 0; snippet->m_transition && k < snippet->m_numTransitions; k++)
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

// Reads a count, which must not be more than the size of the file (each
// item takes at least one character of it).
static int _mlReadCount(FILE* in, unsigned long* count, unsigned long filesize)
{
    long value;
    if (fscanf(in,"%ld",&value) != 1 || value < 0 || (unsigned long)value > filesize)
        return 0;
    *count = (unsigned long)value;
    return 1;
}

// Makes an array of count pointers, all NULL.
template <class T> static T** _mlNewArray(unsigned long count)
{
    T** array = new T*[count];
    for (unsigned long i = 0; i < count; i++)
        array[i] = NULL;
    return array;
}

// Reads the registry from the text of a character registry file. NULL is
// returned when the text is not a whole registry.
static Mle3dCharacterRegistry* _mlReadCharacterRegistry(FILE* in, unsigned long filesize)
{
    // The names are MLE_NAME_LENGTH characters with the NUL.
#define MLE_NAME_FORMAT "%31s"
    char magic[MLE_NAME_LENGTH];
    if (fscanf(in,MLE_NAME_FORMAT,magic) != 1 || strcmp(magic,MLE_3D_CHAR_MAGIC) != 0)
        return NULL;

    Mle3dCharacterRegistry* registry = new Mle3dCharacterRegistry;
    registry->m_numCharacters = 0;
    registry->m_character = NULL;

    // Read Character Registry
    if (fscanf(in,MLE_NAME_FORMAT,registry->m_name) != 1 ||
        ! _mlReadCount(in,&registry->m_numCharacters,filesize))
        goto fail;
#ifdef MLE_DEBUG
printf("Registry name is %s\n",registry->m_name);
printf("Number of characters is %lu\n",registry->m_numCharacters);
#endif
    registry->m_character = _mlNewArray<Mle3dCharacter>(registry->m_numCharacters);

    // Read Characters
    for (unsigned long i = 0; i < registry->m_numCharacters; i++)
    {
        Mle3dCharacter* character = new Mle3dCharacter;
        character->m_numSnippets = 0;
        character->m_snippet = NULL;
        registry->m_character[i] = character;
        if (fscanf(in,MLE_NAME_FORMAT,character->m_name) != 1 ||
            ! _mlReadCount(in,&character->m_numSnippets,filesize))
            goto fail;
#ifdef MLE_DEBUG
printf("Character name is %s\n",character->m_name);
printf("Number of snippets is %lu\n",character->m_numSnippets);
#endif
        character->m_snippet = _mlNewArray<Mle3dSnippet>(character->m_numSnippets);

        // Read Snippets
        for (unsigned long j = 0; j < character->m_numSnippets; j++)
        {
            Mle3dSnippet* snippet = new Mle3dSnippet;
            snippet->m_numTransitions = 0;
            snippet->m_transition = NULL;
            character->m_snippet[j] = snippet;
            if (fscanf(in,MLE_NAME_FORMAT,snippet->m_name) != 1 ||
                fscanf(in,"%hu %hu",&snippet->m_startFrame,&snippet->m_endFrame) != 2 ||
                ! _mlReadCount(in,&snippet->m_numTransitions,filesize))
                goto fail;
#ifdef MLE_DEBUG
printf("Snippet name is %s\n",snippet->m_name);
printf("Snippet frame range is from %d to %d\n",snippet->m_startFrame,snippet->m_endFrame);
printf("Number of transitions is %lu\n",snippet->m_numTransitions);
#endif
            snippet->m_transition = _mlNewArray<Mle3dTransition>(snippet->m_numTransitions);

            // Read Transitions
            for (unsigned long k = 0; k < snippet->m_numTransitions; k++)
            {
                Mle3dTransition* transition = new Mle3dTransition;
                snippet->m_transition[k] = transition;
                if (fscanf(in,MLE_NAME_FORMAT,transition->m_name) != 1 ||
                    fscanf(in,MLE_NAME_FORMAT,transition->m_event) != 1 ||
                    fscanf(in,"%d",&transition->m_targetIndex) != 1 ||
                    fscanf(in,MLE_NAME_FORMAT,transition->m_targetName) != 1 ||
                    fscanf(in,"%hu %hu",&transition->m_fromFrame,&transition->m_toFrame) != 2)
                    goto fail;
#ifdef MLE_DEBUG
printf("Transition name is %s\n",transition->m_name);
printf("Transition event is %s\n",transition->m_event);
printf("Transition target snippet index is %d\n",transition->m_targetIndex);
printf("Transition target snippet name is %s\n",transition->m_targetName);
printf("Transition changes frame from %d to %d\n",transition->m_fromFrame,transition->m_toFrame);
#endif
            }
        }
    }
#undef MLE_NAME_FORMAT
    return registry;

fail:
    _mlDeleteCharacterRegistry(registry);
    return NULL;
}

void Mle3dCharacterRegistry::release(Mle3dCharacterRegistry* registry)
{
    _mlDeleteCharacterRegistry(registry);
}

Mle3dCharacterRegistry* Mle3dCharacterRegistry::read(char* filename)
{
    Mle3dCharacterRegistry* registry = NULL;

    if (filename)
    {
        FILE* in = fopen(filename,"r");
        if (in != NULL)
        {
            struct stat status;
            if (fstat(fileno(in),&status) == 0 && status.st_size > 0)
                registry = _mlReadCharacterRegistry(in,(unsigned long)status.st_size);
            fclose(in);
            if (! registry)
                fprintf(stderr,"Mle3dCharacterRegistry::Error--Could not load character(s) from file %s.\n",filename);
        }
        else
            fprintf(stderr,"Mle3dCharacterRegistry::Error--Could not find character registry file %s.\n",filename);
    }
    else
        fprintf(stderr,"Mle3dCharacterRegistry::Error--No filename given for character registry.\n");

    return registry;
}


#ifdef MLE_DEBUG

void Mle3dTransition::print(Mle3dTransition* t, FILE* out)
{
    if (!out) out = stdout;
    if (t)
    { 
        fprintf(out,"Name=%s\n",t->m_name);
        fprintf(out,"            event=%s\n",t->m_event);
        fprintf(out,"            fromFrame=%d\n",t->m_fromFrame);
        fprintf(out,"            toFrame=%d\n",t->m_toFrame);
    }
}


void Mle3dSnippet::print(Mle3dSnippet* snippet, FILE* out)
{
    if (!out) out = stdout;
    if (snippet)
    { 
        fprintf(out,"Name=%s\n",snippet->m_name);
        fprintf(out,"            startFrame=%d\n",snippet->m_startFrame);
        fprintf(out,"            endFrame=%d\n",snippet->m_endFrame);
        fprintf(out,"            Transitions:\n");

        Mle3dTransition** transitionList = Mle3dSnippet::getTransitionList(snippet);
        for (unsigned int i = 0; i < snippet->m_numTransitions; i++)
            Mle3dTransition::print(transitionList[i],out);
        delete [] transitionList;
    }
}


void Mle3dCharacter::print(Mle3dCharacter* character, FILE* out)
{ 
    if (!out) out = stdout;
    if (character)
    {
        fprintf(out,"Character name=%s\n",character->m_name);
        fprintf(out,"Number of Snippets: %lu\n",character->m_numSnippets);
     
        Mle3dSnippet* snippet;
        for (unsigned int i = 0; i < character->m_numSnippets; i++)
        { 
             snippet = Mle3dCharacter::getSnippet(character,i);
             fprintf(out,"Snippet %d:\n",i);
             Mle3dSnippet::print(snippet,out);
        }
    }
}


void Mle3dCharacterRegistry::print(Mle3dCharacterRegistry* registry, FILE* out)
{
    if (!out) out = stdout;
    if (registry)
    {
        fprintf(out,"Registry name=%s\n",registry->m_name);
        fprintf(out,"Number of Characters=%lu\n",registry->m_numCharacters);
        for (unsigned int i = 0; i < registry->m_numCharacters; i++)
            Mle3dCharacter::print(Mle3dCharacterRegistry::getCharacter(registry,i),out);
    }
}

#endif /* MLE_DEBUG */
