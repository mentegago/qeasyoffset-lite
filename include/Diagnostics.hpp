#pragma once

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
}
