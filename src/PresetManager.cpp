#include "PresetManager.hpp"

#include <algorithm>
#include <filesystem>

#include "UnityEngine/Quaternion.hpp"
#include "beatsaber-hook/shared/config/config-utils.hpp"
#include "beatsaber-hook/shared/utils/utils-functions.h"
#include "main.hpp"
#include "rapidjson-macros/shared/macros.hpp"

#include "PresetTypes.hpp"

using namespace UnityEngine;

namespace QuestLite::PresetManager {
    namespace {
        AppliedOffsets currentOffsets{};

        // pivotPosition + rotation * (0, 0, zOffset), matching EasyOffset PC's
        // TransformUtils.GetSaberTranslation exactly (see investigation/01 and 02).
        // Preset positions/zOffset are stored in centimeters on disk; the game wants meters.
        constexpr float kPositionUnitScale = 0.01f;

        HandOffset ComputeHandOffset(PresetVector3 const& pivotPositionCm, PresetVector3 const& rotationEulerDeg, float zOffsetCm) {
            Vector3 pivotMeters(pivotPositionCm.x * kPositionUnitScale, pivotPositionCm.y * kPositionUnitScale, pivotPositionCm.z * kPositionUnitScale);
            Vector3 rotationEuler(rotationEulerDeg.x, rotationEulerDeg.y, rotationEulerDeg.z);
            Quaternion rotation = Quaternion::Euler(rotationEuler);

            Vector3 zOffsetVector(0.0f, 0.0f, zOffsetCm * kPositionUnitScale);
            Vector3 rotationCausedOffset = Quaternion::op_Multiply(rotation, zOffsetVector);

            HandOffset result;
            result.position = Vector3::op_Addition(pivotMeters, rotationCausedOffset);
            result.rotationEuler = rotationEuler;
            return result;
        }
    }

    void Init() {
        // Deliberately does not call ApplyByName() here: that goes through
        // ComputeHandOffset(), which calls real IL2CPP-backed engine functions
        // (Quaternion::Euler, etc.). Init() runs from setup(), which happens BEFORE
        // il2cpp_functions::Init() (called from late_load()) has resolved those function
        // pointers - calling them this early crashes on every launch once a preset has
        // ever been selected (i.e. the config is no longer empty). See ApplyPersistedSelection().
        ConfigUtils::ConfigParent<ModConfig_t>::Init(modInfo);
        std::filesystem::create_directories(GetPresetsDir());
    }

    void ApplyPersistedSelection() {
        auto selected = getModConfig().selectedPreset.GetValue();
        if (selected.empty()) return;

        if (!ApplyByName(selected)) {
            PaperLogger.warn("Could not re-apply last selected preset '{}' on startup", selected);
        }
    }

    std::string GetPresetsDir() {
        return getDataDir(modInfo) + "Presets/";
    }

    std::vector<std::string> ListPresetNames() {
        std::vector<std::string> names;

        std::error_code ec;
        auto dir = std::filesystem::directory_iterator(GetPresetsDir(), ec);
        if (ec) return names;

        for (auto const& entry : dir) {
            if (!entry.is_regular_file()) continue;
            if (entry.path().extension() != ".json") continue;
            names.push_back(entry.path().filename().replace_extension().string());
        }

        std::sort(names.begin(), names.end());
        return names;
    }

    bool ApplyByName(std::string const& name) {
        std::string path = GetPresetsDir() + name + ".json";

        if (!fileexists(path)) {
            PaperLogger.error("Preset '{}' not found at '{}'", name, path);
            return false;
        }

        // EasyOffset PC writes presets with File.WriteAllText(path, json, Encoding.UTF8),
        // and .NET's Encoding.UTF8 prepends a UTF-8 BOM by default. rapidjson's parser
        // doesn't skip it, so every load fails with "string could not be parsed as json"
        // unless we strip it ourselves first.
        std::string content = readfile(path);
        constexpr std::string_view utf8Bom = "\xEF\xBB\xBF";
        if (content.starts_with(utf8Bom)) {
            content.erase(0, utf8Bom.size());
        }

        EasyOffsetPreset preset;
        try {
            preset = ReadFromString<EasyOffsetPreset>(content);
        } catch (std::exception const& e) {
            PaperLogger.error("Failed to load preset '{}': {}", name, e.what());
            return false;
        }

        if (preset.version.has_value() && preset.version.value() != "2.0") {
            PaperLogger.error("Preset '{}' has unsupported version '{}' (only \"2.0\" is supported)", name, preset.version.value());
            return false;
        }

        currentOffsets.left = ComputeHandOffset(preset.leftSaberPivotPosition, preset.leftSaberRotationEuler, preset.leftSaberZOffset);
        currentOffsets.right = ComputeHandOffset(preset.rightSaberPivotPosition, preset.rightSaberRotationEuler, preset.rightSaberZOffset);

        getModConfig().selectedPreset.SetValue(name);
        PaperLogger.info("Applied preset '{}'", name);
        return true;
    }

    AppliedOffsets const& Current() {
        return currentOffsets;
    }
}
