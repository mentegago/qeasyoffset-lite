#pragma once

#include <string>

#include "UnityEngine/Quaternion.hpp"
#include "UnityEngine/Vector3.hpp"

namespace QuestLite::Diagnostics {
    // TEMPORARY: investigating why the applied offset doesn't match PC EasyOffset. Logs
    // _viewAnchorTransform's baked-in local pose per hand (a transform we never touch - tells
    // us whether the game's own official per-controller-type profile bakes a non-identity
    // offset into it) and the ancestor chain of any live Saber component (parent, grandparent,
    // ... - tells us whether the saber is actually parented under VRController.transform,
    // which we modify, or under _viewAnchorTransform, which we don't).
    //
    // Call on demand (e.g. from a settings-menu button) rather than automatically on the first
    // Update() call: that fired within a second or two of the VR rig activating, well before a
    // manually-attached logcat capture could realistically be running yet.
    void DumpNow();

    // The settings menu (and therefore DumpNow(), triggered from a button there) isn't
    // reachable once you're actually in a level, but that's where the Saber ancestry chain
    // actually exists. Safe to call every frame (bounded, non-recursive, single linear walk
    // up - no fan-out into children): cheaply retries until a Saber is found or a fixed
    // attempt budget is exhausted, then does nothing further. Unlike the original menu-only
    // automatic dump, reaching a level takes long enough (navigating menus, picking a song)
    // that a manually-attached logcat capture has plenty of time to already be running.
    void TryDumpSaberAncestryAutomatically();

    // Logs the exact numbers going through the offset pipeline for the gameplay-confirmed
    // "RightHand"/"LeftHand" VRController (not the menu pointer ones): the raw tracked
    // position/rotation read from GetNodePose, the preset-derived offset being applied, and
    // the final world position/rotation that results. Call from inside the VRController_Update
    // hook, after computing everything but before returning.
    //
    // Logs periodically (roughly once a second per hand), not once - there's no way to
    // reliably catch a single one-shot log at the exact moment you're holding a specific
    // pose, so instead you can hold still for a moment at your own pace and read back
    // whatever was logged during that window. Cheap to call unconditionally; no-ops
    // immediately if gameObjectName doesn't match "RightHand"/"LeftHand" or it isn't time
    // for the next periodic log yet.
    void LogAppliedOffsetPeriodically(
        bool isLeft, std::string const &gameObjectName, UnityEngine::Vector3 trackedPos, UnityEngine::Vector3 trackedRotEuler,
        UnityEngine::Vector3 offsetPosition, UnityEngine::Vector3 offsetRotationEuler, UnityEngine::Vector3 finalWorldPos,
        UnityEngine::Vector3 finalWorldRotEuler
    );
}
