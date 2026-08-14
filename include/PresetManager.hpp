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

        // EXPERIMENTAL: our own diagnostics found the gameplay controller's official baseline
        // offset (_viewAnchorTransform) is identity, meaning this correction shouldn't be
        // needed - but that's a Quest-only measurement, not a comparison against PC. This lets
        // it be A/B tested without a rebuild: applies EasyOffset PC's own dormant
        // TransformUtils.RemoveOculusModeOffsets (rotate -40 deg on X, then translate 0.055m
        // along the new local Z) to the raw tracked pose before the preset offset, on the
        // chance that correction is real on Quest even though our own measurement didn't
        // detect it via this particular transform.
        CONFIG_VALUE(applyOculusModeCorrection, bool, "ApplyOculusModeCorrection", false);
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
