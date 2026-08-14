#include "ControllerOffset.hpp"

#include "GlobalNamespace/VRController.hpp"
#include "UnityEngine/Pose.hpp"
#include "UnityEngine/Resources.hpp"

using namespace GlobalNamespace;
using namespace UnityEngine;

namespace QuestLite {
    void RefreshActiveControllers() {
        for (auto &controller : Resources::FindObjectsOfTypeAll<VRController *>()) {
            Pose pose;
            // Goes through our own hook in main.cpp (or the vanilla implementation when
            // disabled) - this is the same call the game itself makes internally, just
            // triggered on demand instead of waiting for a rare engine event.
            if (controller->TryGetControllerOffset(pose)) {
                controller->UpdateAnchorOffsetPose(pose);
            }
        }
    }
}
