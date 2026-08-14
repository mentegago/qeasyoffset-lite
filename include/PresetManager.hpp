#pragma once

#include <string>
#include <vector>

#include "UnityEngine/Vector3.hpp"
#include "config-utils/shared/config-utils.hpp"

namespace QuestLite {
    // Per-hand offset already converted into the units/space the game wants:
    // position in meters, rotation as Euler degrees. Computed once when a preset is
    // loaded (not per-frame) - see PresetManager.cpp for the exact formula, which
    // mirrors EasyOffset PC's TransformUtils.GetSaberTranslation.
    struct HandOffset {
        UnityEngine::Vector3 position{0.0f, 0.0f, 0.0f};
        UnityEngine::Vector3 rotationEuler{0.0f, 0.0f, 0.0f};
    };

    struct AppliedOffsets {
        HandOffset left;
        HandOffset right;
    };

    DECLARE_CONFIG(ModConfig) {
        // Off by default - there's nothing to apply until the user has picked a preset,
        // and defaulting to "on" would be a lie about what the mod is currently doing.
        CONFIG_VALUE(enabled, bool, "Enabled", false);
        CONFIG_VALUE(selectedPreset, std::string, "SelectedPreset", std::string(""));

        // Manual per-hand position nudge, in centimeters, layered on top of whatever the
        // selected preset computes - lets the user correct for a preset that's close but not
        // quite right without needing to regenerate it. See main.cpp's VRController_Update
        // hook for where this gets added to the preset's own offset.
        CONFIG_VALUE(leftAdjustX, float, "LeftAdjustX", 0.0f);
        CONFIG_VALUE(leftAdjustY, float, "LeftAdjustY", 0.0f);
        CONFIG_VALUE(leftAdjustZ, float, "LeftAdjustZ", 0.0f);
        CONFIG_VALUE(rightAdjustX, float, "RightAdjustX", 0.0f);
        CONFIG_VALUE(rightAdjustY, float, "RightAdjustY", 0.0f);
        CONFIG_VALUE(rightAdjustZ, float, "RightAdjustZ", 0.0f);
    };

    namespace PresetManager {
        // Must be called once from setup(), before anything else in this namespace is used.
        // Safe to call before il2cpp_functions::Init() - does no IL2CPP-backed work.
        void Init();

        // Re-applies whatever preset was selected on a previous run, if any. Must be called
        // from late_load(), AFTER il2cpp_functions::Init() - ApplyByName() calls real
        // IL2CPP-backed engine functions (Quaternion::Euler etc.) via ComputeHandOffset(),
        // which crashes if those function pointers haven't been resolved yet.
        void ApplyPersistedSelection();

        // Absolute path to the folder presets are read from, creating it if missing.
        std::string GetPresetsDir();

        // Preset file names (without ".json"), sorted alphabetically.
        std::vector<std::string> ListPresetNames();

        // Parses <name>.json from the presets folder and, if valid, makes it the
        // active offset (Current()) and persists the selection to ModConfig.
        // Returns false (leaving the previous offset active) if the file is
        // missing, malformed, or not a "2.0" EasyOffset preset.
        bool ApplyByName(std::string const& name);

        // The offset currently in effect. Defaults to zero/identity (i.e. no-op)
        // until a preset is successfully applied.
        AppliedOffsets const& Current();
    }
}
