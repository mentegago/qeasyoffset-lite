#pragma once

namespace QuestLite {
    // Beat Saber only re-applies a controller's offset (VRController.UpdateAnchorOffsetPose,
    // via TryGetControllerOffset) at specific moments - controller init and a rare "tracking
    // reference changed" event - never every frame. So changing the enabled toggle or the
    // selected preset has no visible effect until something forces a re-application. This
    // finds every live VRController and does that explicitly. Call after any change to
    // PresetManager's enabled/current-preset state.
    void RefreshActiveControllers();
}
