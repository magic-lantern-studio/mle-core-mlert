# Overview

**libmlert** is the Runtime Engine of [Magic Lantern](https://github.com/magic-lantern-studio): the core that loads a title and runs it, frame by frame. It is built in three flavors, and these pages describe the **inventor** flavor. [Choose another flavor](../index.html).

The **inventor** flavor is the Open Inventor version of the Runtime Engine. It is built from the rehearsal sources and loads a Digital Workprint. It is compiled with `MLE_DIGITAL_WORKPRINT`. Compared with the runtime flavor, it keeps the names, class information and instance registries of actors, roles, sets, stages, groups, scenes and media references, which a workprint refers to by name.

The headers are those of [mle-core-mlert](https://github.com/magic-lantern-studio/mle-core-mlert) that the inventor build installs in `$MLE_ROOT/include/mle`. Include one as `#include "mle/MleActor.h"` (with `$MLE_ROOT/include` on the include path), define the macros above, and link with the `libmlert` of this flavor in `$MLE_ROOT/lib/inventor` (`libmlertd` for a Debug build). The library is built on the [workprint](https://magic-lantern-studio.github.io/mle-core-dwp/), [playprint](https://magic-lantern-studio.github.io/mle-core-dpp/), [math](https://magic-lantern-studio.github.io/mle-core-math/) and [utility](https://magic-lantern-studio.github.io/mle-core-util/) libraries.

## Actors, roles, sets and stages

| Header | Provides |
|--------|----------|
| MleActor.h, MleActorClass.h | MleActor, the objects of a title, and the information about their classes |
| MleRole.h, MleRoleClass.h | MleRole, the platform specific part of an actor, which presents it |
| MleSet.h, MleSetClass.h | MleSet, the base class of sets |
| MleStage.h, MleStageClass.h, MleStageFuncs.h | MleStage, the base class of stages, and the functions of stages and sets |

## Groups and scenes

| Header | Provides |
|--------|----------|
| MleGroup.h, MleGroupClass.h | MleGroup, the base class of the groups of actors that are loaded together |
| MleScene.h, MleSceneClass.h | MleScene, the base class of scenes |
| MleDirector.h | MleDirector |

## Scheduling and events

| Header | Provides |
|--------|----------|
| MleScheduler.h | MleScheduler, which runs the work of each frame |
| MlePq.h | MlePQ, a priority queue |
| MleEventDispatcher.h, MleEvent.h | MleEventDispatcher and the events that it dispatches |
| MleKeyboardEvent.h, MleKeyboardPolled.h, MleKeyMap.h | keyboard input, as events or polled |
| MleMouseEvent.h, MleMousePolled.h | mouse input, as events or polled |

## Loading and media

| Header | Provides |
|--------|----------|
| MleLoader.h, MleLoad.h | the loader of the parts of a title, and the functions that load them |
| MleMediaRef.h, MleMediaRefClass.h, MleMediaRefConverter.h | MleMediaRef, the base class of the references to media, and their conversion |
| MleTables.h | the tables of the classes and items of a title |
| MleActorGC.h | MleGCRegistry, for garbage collection |
| MleDso.h | mlLoadDSO(), which loads a dynamic library |

## 3D animation

| Header | Provides |
|--------|----------|
| 3dchar.h | Mle3dCharacter, Mle3dSnippet and Mle3dTransition |
| 3danim.h | Mle3dAnimation and Mle3dSequence |

## Support

| Header | Provides |
|--------|----------|
| MleObject.h | MleObject, a base class of the engine |
| MleMonitor.h, MleNotifier.h | notification when objects are deleted |
| MleProperty.h, MlePropDataset.h | properties and property data sets |
| MlePtrArray.h, MlePtrContainer.h, MlePtrDict.h | containers of pointers |
| MleOpcode.h | operation codes |
| MleRuntime.h | the macros that export and import the symbols of the library |
| MlePlatformData.h, mlPlatformData.h | the data of the platform |

## Unix manual pages

The same reference is available as section 3 manual pages: [download mlert-inventor-man-pages.tar.gz](mlert-inventor-man-pages.tar.gz). To read them:

~~~~{.sh}
mkdir -p mlert-inventor-man && tar -xzf mlert-inventor-man-pages.tar.gz -C mlert-inventor-man
man -M "$PWD/mlert-inventor-man" MleStage
~~~~

## About these pages

The reference is generated from the headers as they are, including what only a Debug build (`MLE_DEBUG`) declares. Many declarations have no description yet.
