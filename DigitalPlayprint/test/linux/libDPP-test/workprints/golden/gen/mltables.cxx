/*
 * This file contains the mastered tables for accessing Actor Types
 * and their registered properties. It also contains tables for accessing
 * Role Types and Set Instances
 *
 * Automatically generated code.
 *      File: mltables.cxx
 *	Date: MASKED
 */

/* Include system header files. */
#include <string.h>
#ifdef _WINDOWS
#include <stddef.h>
#endif /* _WINDOWS */

/* Include Magic Lantern Runtime Engine header files. */
#include "mle/mlTypes.h"
#include "mle/MleActor.h"
#include "mle/MleRole.h"
#include "mle/MleSet.h"
#include "mle/MleGroup.h"
#include "mle/MleScene.h"
#include "mle/MleMediaRef.h"
#include "mle/MleTables.h"

/*
 * These includes are for the Actor classes and Set classes
 * used in this title.  They are needed to calculate the
 * Actor and Set properties offset entries in the 
 * mlRTActorProperties and mlRTSetProperties tables.
 */

#include "a.h"
#include "b.h"
#include "mid.h"
#include "g.h"
#include "s.h"

/*
 * Declare external Actor class constructor references
 */

extern MleActor *_mlCreateA(void);
extern MleActor *_mlCreateB(void);

/*
 * Declare external Role class constructor references. These
 * are used to access Role constructors.  There is one entry
 * in this table for each Role class in this title, and the
 * name usually used to access the Role constructor is an
 * index into this table.
 */

extern MleRole *_mlCreateR2(MleActor *a);

/*
 * Declare external Set class constructor references. These
 * list the static constructors for the Sets and have a slot for
 * the resulting pointer to the Set object. The name used to
 * access a Set resolve to an index into this table.
 */

extern MleSet *_mlCreateMid(void);
extern MleSet *_mlCreateMid(void);

/*
 * Declare external Group class constructor references. These
 * are used to access Group constructors.  There is one entry
 * in this table for each Group class in this title, and the
 * name usually used to access the Group constructor is an
 * index into this table.
 */

extern MleGroup *_mlCreateMleGroup(void);

/*
 * Declare external Scene class constructor references. These
 * are used to access Scene constructors.  There is one entry
 * in this table for each Scene class in this title, and the
 * name usually used to access the Scene constructor is an
 * index into this table.
 */

extern MleScene *_mlCreateMleScene(void);

/*
 * Declare external MediaRef class constructor references. These
 * are used to access MediaRef constructors.  There is one entry
 * in this table for each MediaRef class, and the name usually
 * used to access the constructor is an index into this table.
 */


/*
 * Declare global property descriptors per Actor. This table
 * maps an integer index into the struct offset of a particular
 * property value in an Actor.  It is used when an Actor Group
 * is loaded, to determine where to bcopy the property values
 * into.  The index values into this table appear within the
 * Group load byte code.
 */

MleRTPropertyEntry mlRTActorProperties[] = {
    { MLE_PROPERTY_ENTRY(A, p) },
    { MLE_PROPERTY_ENTRY(B, q) },
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTActorPropertyLength = sizeof(mlRTActorProperties) / sizeof(mlRTActorProperties[0]);
#endif /* MLE_DEBUG */

/*
 * Declare global title store of Actor types. This table contains:
 *     The static constructor for the Actor.
 *     The offset into the property table where this Actor's
 *         properties begin.
 * It is used to find the Actor constructors.  Actor Group chunks
 * reference entries in this table by index.
 */

MleRTActorClassEntry mlRTActorClass[] = {
#if defined(MLE_DEBUG)
    { _mlCreateA, 0, sizeof(A) },
    { _mlCreateB, 1, sizeof(B) },
#else
    { _mlCreateA, 0 },
    { _mlCreateB, 1 },
#endif /* MLE_DEBUG */
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTActorClassLength = sizeof(mlRTActorClass) / sizeof(mlRTActorClass[0]);
#endif /* MLE_DEBUG */

/*
 * Declare global title store of Group types. This table contains:
 *     The static constructor for the Group.
 * It is used to find the Group constructors.  Group chunks
 * reference entries in this table by index.
 */

MleRTGroupClassEntry mlRTGroupClass[] = {
#if defined(MLE_DEBUG)
    { _mlCreateMleGroup, sizeof(MleGroup) },
#else
    { _mlCreateMleGroup },
#endif /* MLE_DEBUG */
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTGroupClassLength = sizeof(mlRTGroupClass) / sizeof(mlRTGroupClass[0]);
#endif /* MLE_DEBUG */


/*
 * Declare global title store of Scene types. This table contains:
 *     The static constructor for the Scene.
 * It is used to find the scene constructors.  Scene chunks
 * reference entries in this table by index.
 */

MleRTSceneClassEntry mlRTSceneClass[] = {
#if defined(MLE_DEBUG)
    { _mlCreateMleScene, sizeof(MleScene) },
#else
    { _mlCreateMleScene },
#endif /* MLE_DEBUG */
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTSceneClassLength = sizeof(mlRTSceneClass) / sizeof(mlRTSceneClass[0]);
#endif /* MLE_DEBUG */


/* Declare global title store of Role Types. */
MleRTRoleClassEntry mlRTRoleClass[] = {
#if defined(MLE_DEBUG)
    { _mlCreateR2 },
#else
    { _mlCreateR2 },
#endif /* MLE_DEBUG */
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTRoleClassLength = sizeof(mlRTRoleClass) / sizeof(mlRTRoleClass[0]);
#endif /* MLE_DEBUG */

/*
 * Declare global property descriptors per Set. This table
 * maps an integer index into the struct offset of a particular
 * property value in a Set.  It is used when a Set
 * is loaded, to determine where to bcopy the property values
 * into.  The index values into this table appear within the
 * Group load byte code.
 */

MleRTPropertyEntry mlRTSetProperties[] = {
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTSetPropertyLength = sizeof(mlRTSetProperties) / sizeof(mlRTSetProperties[0]);
#endif /* MLE_DEBUG */

/*
 * Declare global title store of Set types. This table contains:
 *     The static constructor for the Set.
 *     The offset into the property table where this Set's
 *         properties begin.
 * It is used to find the Set constructors.  Set chunks
 * reference entries in this table by index.
 */

MleRTSetClassEntry mlRTSetClass[] = {
#if defined(MLE_DEBUG)
    { _mlCreateMid, 0, sizeof(Mid) },
#else
    { _mlCreateMid, 0 },
#endif /* MLE_DEBUG */
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTSetClassLength = sizeof(mlRTSetClass) / sizeof(mlRTSetClass[0]);
#endif /* MLE_DEBUG */

/*
 * Declare global title store of Sets. This table maps a
 * runtime set name (an index into this table) into a Set
 * constructor and the pointer to its instance.
 */

MleRTSetEntry mlRTSet[] = {
#if defined(MLE_DEBUG)
    { _mlCreateMid, NULL },
    { _mlCreateMid, NULL },
#else
    { _mlCreateMid, NULL },
    { _mlCreateMid, NULL },
#endif /* MLE_DEBUG */
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTSetLength = sizeof(mlRTSet) / sizeof(mlRTSet[0]);
#endif /* MLE_DEBUG */

/*
 * Declare global title store of MediaRefs. This table maps a
 * runtime MediaRef name (an index into this table) into a MediaRef
 * constructor.
 */

MleRTMediaRefEntry mlRTMediaRef[] = {
#if defined(MLE_DEBUG)
#else
#endif /* MLE_DEBUG */
    { NULL }
};

#if defined(MLE_DEBUG)
int mlRTMediaRefLength = sizeof(mlRTMediaRef) / sizeof(mlRTMediaRef[0]);
#endif /* MLE_DEBUG */

