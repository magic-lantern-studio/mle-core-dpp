# Overview

The Digital Playprint libraries of [Magic Lantern](https://github.com/magic-lantern-studio) deal with the Digital Playprint, the form of a title that the Runtime Engine loads. A playprint is made, or mastered, from a Digital Workprint. These pages describe the public headers of [mle-core-dpp](https://github.com/magic-lantern-studio/mle-core-dpp), which are installed in `$MLE_ROOT/include/mle`.

| Library | For |
|---------|-----|
| `libdpp` | the workprint items that write the parts of a playprint |
| `libplayprint` | reading a playprint |
| `libDPPGen` | generating the code and build files of a title |

A Debug build of a library has the postfix `d`, such as `libdppd`. Include a header as `#include "mle/DppItem.h"` (with `$MLE_ROOT/include` on the include path). The libraries are built on the [workprint](https://magic-lantern-studio.github.io/mle-core-dwp/), [math](https://magic-lantern-studio.github.io/mle-core-math/) and [utility](https://magic-lantern-studio.github.io/mle-core-util/) libraries.

## libdpp: workprint items that write a playprint

The classes of libdpp extend those of the workprint library, such as MleDppActor, which is an MleDwpActor. They also derive from MleDppItem, whose write() functions write the item to an MleDppActorGroupOutput or an MleDppSceneOutput.

| Header | Provides |
|--------|----------|
| Dpp.h | mleDppInit(), which initializes the library |
| DppItem.h | MleDppItem, the base of the items that can be written |
| DppActorGroupOutput.h, DppSceneOutput.h | the outputs that actor groups and scenes are written to |
| DppScene.h, DppGroup.h, DppGroupRef.h | scenes, groups and references to groups |
| DppActor.h, DppActorSet.h, DppProperty.h | actors, sets of actors and properties |
| DppRoleBinding.h, DppRoleAttachment.h, DppSet.h | roles and sets |
| DppTblMgr.h | tables of the classes and items of a title |

### Data types

| Header | Provides |
|--------|----------|
| DppDatatype.h, DppType.h | MleDppDatatype, the base of the data types, and common type utilities |
| DppInt.h, DppFloat.h, DppScalar.h, DppString.h, DppEnum.h | numbers, strings and enumerations |
| DppVector2.h, DppVector3.h, DppVector4.h, DppRotation.h, DppTransform.h, DppMatrix34.h | vectors, rotations and transforms |
| DppArray.h, DppIntArray.h, DppFloatArray.h, DppScalarArray.h, DppVector3Array.h, DppFloat3.h, DppFloat4.h | arrays and tuples |
| DppVoidStarType.h | MleDppVoidStar and MleDppMediaRef |
| agopcode.h | the operation codes of the actor groups |

## libplayprint: reading a playprint

| Header | Provides |
|--------|----------|
| ppinput.h | MleDppInput, which reads playprint files |
| pp.h | the table of contents of a playprint, for reading and writing |
| chunk.h | the chunks of a playprint |
| playprnt.h | definitions shared with C programs |

## libDPPGen: generating a title

| Header | Provides |
|--------|----------|
| DppGenCode.h | MleDppGenCode, which generates application code from templates |
| DppGenMakefile.h | MleDppGenMakefile, which generates Makefiles |
| DppGenAnt.h | MleDppGenAnt, which generates Apache Ant build files |

## Unix manual pages

The same reference is available as section 3 manual pages: [download dpp-man-pages.tar.gz](dpp-man-pages.tar.gz). To read them:

~~~~{.sh}
mkdir -p dpp-man && tar -xzf dpp-man-pages.tar.gz -C dpp-man
man -M "$PWD/dpp-man" MleDppInput
~~~~

## About these pages

The reference is generated from the headers as they are, including what only a Debug build (`MLE_DEBUG`) declares. Some declarations have no description yet.

The description of the DPP library in Dpp.h is on [its own page](@ref dpp_library). It predates the current builds, so its library names and build instructions are out of date.
