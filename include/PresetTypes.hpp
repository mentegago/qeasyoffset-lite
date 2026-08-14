#pragma once

// JSON shape of an EasyOffset (PC) preset file, "Version": "2.0".
// See EasyOffset/investigation/02-preset-json-format.md for the full field-by-field
// breakdown - this only declares the fields we actually need to apply an offset
// (pivot position, rotation, Z offset, per hand). Everything else in the real file
// (UnixTimestamp, ControllerType, HasReference/Reference) is display- or
// editor-only in EasyOffset itself and is safe to ignore here.

#include "rapidjson-macros/shared/macros.hpp"

namespace QuestLite {
    // {x, y, z} object, as used for PivotPosition and RotationEuler in the preset file
    DECLARE_JSON_STRUCT(PresetVector3) {
        NAMED_VALUE_DEFAULT(float, x, 0.0f, "x");
        NAMED_VALUE_DEFAULT(float, y, 0.0f, "y");
        NAMED_VALUE_DEFAULT(float, z, 0.0f, "z");
    };

    // Only version "2.0" (ConfigPresetV2) is supported - see investigation/02, V1 predates
    // any Quest-targeted preset and none of the user's PC presets are that old.
    DECLARE_JSON_STRUCT(EasyOffsetPreset) {
        NAMED_VALUE_OPTIONAL(std::string, version, "Version");

        NAMED_VALUE_DEFAULT(PresetVector3, leftSaberPivotPosition, PresetVector3{}, "LeftSaberPivotPosition");
        NAMED_VALUE_DEFAULT(PresetVector3, leftSaberRotationEuler, PresetVector3{}, "LeftSaberRotationEuler");
        NAMED_VALUE_DEFAULT(float, leftSaberZOffset, 0.0f, "LeftSaberZOffset");

        NAMED_VALUE_DEFAULT(PresetVector3, rightSaberPivotPosition, PresetVector3{}, "RightSaberPivotPosition");
        NAMED_VALUE_DEFAULT(PresetVector3, rightSaberRotationEuler, PresetVector3{}, "RightSaberRotationEuler");
        NAMED_VALUE_DEFAULT(float, rightSaberZOffset, 0.0f, "RightSaberZOffset");
    };
}
