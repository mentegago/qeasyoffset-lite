#pragma once

// A minimal subclass of the base game's own VRControllerTransformOffset extension
// point (GlobalNamespace::VRControllerTransformOffset). This is the same, lighter-
// weight hook SaberTailor (both PC and Quest) uses, rather than EasyOffset PC's more
// invasive full VRController.Update replacement - see investigation/04-easyoffsetlite-plan.md
// for why. It just reads whatever PresetManager::Current() currently holds.

#include "GlobalNamespace/VRControllerTransformOffset.hpp"
#include "custom-types/shared/macros.hpp"

DECLARE_CLASS_CODEGEN(QuestLite, ControllerOffset, GlobalNamespace::VRControllerTransformOffset) {
    DECLARE_OVERRIDE_METHOD_MATCH(bool, get_alternativeHandling, &GlobalNamespace::VRControllerTransformOffset::get_alternativeHandling);
    DECLARE_OVERRIDE_METHOD_MATCH(UnityEngine::Vector3, get_leftPositionOffset, &GlobalNamespace::VRControllerTransformOffset::get_leftPositionOffset);
    DECLARE_OVERRIDE_METHOD_MATCH(UnityEngine::Vector3, get_leftRotationOffset, &GlobalNamespace::VRControllerTransformOffset::get_leftRotationOffset);
    DECLARE_OVERRIDE_METHOD_MATCH(UnityEngine::Vector3, get_positionOffset, &GlobalNamespace::VRControllerTransformOffset::get_positionOffset);
    DECLARE_OVERRIDE_METHOD_MATCH(UnityEngine::Vector3, get_rightPositionOffset, &GlobalNamespace::VRControllerTransformOffset::get_rightPositionOffset);
    DECLARE_OVERRIDE_METHOD_MATCH(UnityEngine::Vector3, get_rightRotationOffset, &GlobalNamespace::VRControllerTransformOffset::get_rightRotationOffset);
    DECLARE_OVERRIDE_METHOD_MATCH(UnityEngine::Vector3, get_rotationOffset, &GlobalNamespace::VRControllerTransformOffset::get_rotationOffset);
};

namespace QuestLite {
    // Lazily-created, DontDestroyOnLoad singleton instance - mirrors
    // SaberTailor::getSaberTailorOffset() in Saber-Tailor-quest/src/main.cpp.
    ControllerOffset* GetControllerOffsetInstance();
}
