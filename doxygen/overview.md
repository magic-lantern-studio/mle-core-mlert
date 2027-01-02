# Overview

**libmlert** is the Runtime Engine of [Magic Lantern](https://github.com/magic-lantern-studio): the core that loads a title and runs it, frame by frame.

The headers are those of [mle-core-mlert](https://github.com/magic-lantern-studio/mle-core-mlert) that the builds install in `$MLE_ROOT/include/mle`. Include one as `#include "mle/MleActor.h"` (with `$MLE_ROOT/include` on the include path), define the macros of a flavor, and link with the `libmlert` of that flavor (`libmlertd` for a Debug build). The library is built on the [workprint](https://magic-lantern-studio.github.io/mle-core-dwp/), [playprint](https://magic-lantern-studio.github.io/mle-core-dpp/), [math](https://magic-lantern-studio.github.io/mle-core-math/) and [utility](https://magic-lantern-studio.github.io/mle-core-util/) libraries.

## Flavors

The library is built in three flavors. They share one set of headers, documented here once.

| Flavor | For | Loads | Define | Library in |
|--------|-----|-------|--------|------------|
| Runtime | playing a mastered title | a Digital Playprint | `MLE_DIGITAL_PLAYPRINT` | `$MLE_ROOT/lib/runtime` |
| Rehearsal | playing a title while it is being authored, with an authoring tool | a Digital Workprint | `MLE_REHEARSAL` and `MLE_DIGITAL_WORKPRINT` | `$MLE_ROOT/lib/rehearsal` |
| Inventor | the Open Inventor version of the engine | a Digital Workprint | `MLE_DIGITAL_WORKPRINT` | `$MLE_ROOT/lib/inventor` |

## Differences between the flavors

A declaration that only some flavors have is marked where it is described, and each kind has a list:

- [Runtime flavor only](runtimeonly.html): loading by index from a Playprint
- [Rehearsal and inventor flavors only](workprintonly.html): the names, class information and instance registries that a Workprint refers to by name
- [Rehearsal flavor only](rehearsalonly.html): the support for authoring, such as picking, manipulators, render modes and the requests between the player and the authoring tool

Where the flavors differ otherwise, the class or file says so under **Flavors**. In brief:

- **Declared everywhere, built into some.** The runtime library does not implement the class information classes (MleActorClass, MleGroupClass, MleMediaRefClass, MleRoleClass, MleSceneClass, MleSetClass and MleStageClass). Only the runtime library reads Playprints. The inventor library does not implement the event identifier functions of MleEvent.h.
- **Defined differently.** The class macros (MLE_ACTOR_HEADER and the like), the reference macros of MleLoad.h, and the type MlMediaRef differ between the runtime flavor and the others.
- **Laid out differently.** Members that only some flavors declare change the size of the classes, and MleObject has another base class in the rehearsal flavor. Compile an application with the macros of the library that it links with.
- **mlPlatformData.h.** The runtime flavor installs its own copy, which is the one described here. It also supports GTK (`MLE_GTK`).

## Headers

| Header | Provides |
|--------|----------|
| MleActor.h, MleActorClass.h | MleActor, the objects of a title, and the information about their classes |
| MleRole.h, MleRoleClass.h | MleRole, the platform specific part of an actor, which presents it |
| MleSet.h, MleSetClass.h | MleSet, the base class of sets |
| MleStage.h, MleStageClass.h, MleStageFuncs.h | MleStage, the base class of stages, and the functions of stages and sets |
| MleGroup.h, MleGroupClass.h | MleGroup, the base class of the groups of actors that are loaded together |
| MleScene.h, MleSceneClass.h | MleScene, the base class of scenes |
| MleDirector.h | MleDirector |
| MleScheduler.h | MleScheduler, which runs the work of each frame |
| MleTask.h | MleTask, which runs a function on a thread of its own |
| MlePq.h | MlePQ, a priority queue |
| MleEventDispatcher.h, MleEvent.h | MleEventDispatcher and the events that it dispatches |
| MleKeyboardEvent.h, MleKeyboardPolled.h, MleKeyMap.h | keyboard input, as events or polled |
| MleMouseEvent.h, MleMousePolled.h | mouse input, as events or polled |
| MleLoader.h, MleLoad.h | the loader of the parts of a title, and the functions that load them |
| MleMediaRef.h, MleMediaRefClass.h, MleMediaRefConverter.h | MleMediaRef, the base class of the references to media, and their conversion |
| MleTables.h | the tables of the classes and items of a title |
| MleActorGC.h | MleGCRegistry, for garbage collection |
| MleDso.h | mlLoadDSO(), which loads a dynamic library |
| player.h | the requests between the player and the authoring tool; installed by the rehearsal flavor only |
| 3dchar.h | Mle3dCharacter, Mle3dSnippet and Mle3dTransition |
| 3danim.h | Mle3dAnimation and Mle3dSequence |
| MleObject.h | MleObject, a base class of the engine |
| MleMonitor.h, MleNotifier.h | notification when objects are deleted |
| MleProperty.h, MlePropDataset.h | properties and property data sets |
| MlePtrArray.h, MlePtrContainer.h, MlePtrDict.h | containers of pointers |
| MleOpcode.h | operation codes |
| MleRuntime.h | the macros that export and import the symbols of the library |
| MlePlatformData.h, mlPlatformData.h | the data of the platform |

## Unix manual pages

The same reference is available as section 3 manual pages: [download mlert-man-pages.tar.gz](mlert-man-pages.tar.gz). To read them:

~~~~{.sh}
mkdir -p mlert-man && tar -xzf mlert-man-pages.tar.gz -C mlert-man
man -M "$PWD/mlert-man" mle-core-mlert
~~~~

The `mle-core-mlert` page is this overview. There is a page for each class, such as `MleStage`, and for the lists `runtimeonly`, `workprintonly` and `rehearsalonly`.

## About these pages

The reference is generated from the headers as they are, including what only a Debug build (`MLE_DEBUG`) declares. Many declarations have no description yet.
