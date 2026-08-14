#include "UI/SettingsMenu.hpp"

#include <algorithm>

#include "Diagnostics.hpp"
#include "HMUI/ViewController.hpp"
#include "PresetManager.hpp"
#include "bsml/shared/BSML.hpp"
#include "main.hpp"

using namespace BSML::Lite;

namespace QuestLite::UI {
    namespace {
        BSML::DropdownListSetting* presetDropdown = nullptr;

        ListW<System::Object*> BuildNameList(std::vector<std::string> const& names) {
            auto list = ListW<System::Object*>::New();
            for (auto const& name : names) list->Add(static_cast<System::Object*>(StringW(name).convert()));
            return list;
        }

        // Re-scans the presets folder and refreshes the dropdown's choices/selection.
        // Called on every activation (not just the first) so a preset file copied onto
        // the headset after launch shows up without restarting the game.
        void RefreshDropdown() {
            if (!presetDropdown) return;

            auto names = PresetManager::ListPresetNames();
            presetDropdown->values = BuildNameList(names);
            presetDropdown->UpdateChoices();

            auto selected = getModConfig().selectedPreset.GetValue();
            auto it = std::find(names.begin(), names.end(), selected);
            int selectedIndex = (it != names.end()) ? (int)(it - names.begin()) : -1;
            if (selectedIndex >= 0) presetDropdown->dropdown->SelectCellWithIdx(selectedIndex);
        }
    }

    void RegisterMainMenuButton() {
        // Puts a "QEasyOffset Lite" button in the main menu's left side panel (next to
        // Solo/Multiplayer/etc.), rather than burying this under Settings > Mods. Uses the
        // plain-callback view controller registration, so no dedicated FlowCoordinator or
        // ViewController subclass is needed - same callback shape as RegisterSettingsMenu.
        BSML::Register::RegisterMainMenuViewControllerMethod(
            "QEasyOffset Lite",
            "QEasyOffset Lite",
            "Pick a saber offset preset exported from PC EasyOffset",
            [](HMUI::ViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
                if (firstActivation) {
                    auto* container = CreateScrollableSettingsContainer(self->get_transform());

                    AddConfigValueToggle(container->get_transform(), getModConfig().enabled);

                    CreateText(
                        container->get_transform(),
                        "Copy a PC EasyOffset preset (.json) into:\n" + PresetManager::GetPresetsDir(),
                        {0, 0},
                        {0, 12}
                    )->set_fontSize(3.0f);

                    auto names = PresetManager::ListPresetNames();
                    std::vector<std::string_view> nameViews(names.begin(), names.end());
                    auto selected = getModConfig().selectedPreset.GetValue();

                    presetDropdown = CreateDropdown(container->get_transform(), "Select Preset", selected, nameViews, [](StringW value) {
                        PresetManager::ApplyByName(static_cast<std::string>(value));
                    });

                    CreateUIButton(container->get_transform(), "Refresh List", [] { RefreshDropdown(); });

                    // Manual per-hand nudge (cm), added on top of whatever the selected preset
                    // computes rather than replacing it - see main.cpp's VRController_Update.
                    CreateText(container->get_transform(), "Manual Adjustment (cm)", {0, 0}, {0, 7})->set_fontSize(4.0f);

                    CreateText(container->get_transform(), "Left Hand", {0, 0}, {0, 6})->set_fontSize(3.5f);
                    AddConfigValueIncrementFloat(container->get_transform(), getModConfig().leftAdjustX, 1, 0.5f, -30.0f, 30.0f);
                    AddConfigValueIncrementFloat(container->get_transform(), getModConfig().leftAdjustY, 1, 0.5f, -30.0f, 30.0f);
                    AddConfigValueIncrementFloat(container->get_transform(), getModConfig().leftAdjustZ, 1, 0.5f, -30.0f, 30.0f);

                    CreateText(container->get_transform(), "Right Hand", {0, 0}, {0, 6})->set_fontSize(3.5f);
                    AddConfigValueIncrementFloat(container->get_transform(), getModConfig().rightAdjustX, 1, 0.5f, -30.0f, 30.0f);
                    AddConfigValueIncrementFloat(container->get_transform(), getModConfig().rightAdjustY, 1, 0.5f, -30.0f, 30.0f);
                    AddConfigValueIncrementFloat(container->get_transform(), getModConfig().rightAdjustZ, 1, 0.5f, -30.0f, 30.0f);

                    CreateUIButton(container->get_transform(), "Reset Manual Adjustment", [] {
                        getModConfig().leftAdjustX.SetValue(0.0f);
                        getModConfig().leftAdjustY.SetValue(0.0f);
                        getModConfig().leftAdjustZ.SetValue(0.0f);
                        getModConfig().rightAdjustX.SetValue(0.0f);
                        getModConfig().rightAdjustY.SetValue(0.0f);
                        getModConfig().rightAdjustZ.SetValue(0.0f);
                    });

                    // TEMPORARY: see Diagnostics.hpp. On-demand rather than automatic so it
                    // fires at a moment the user actually has a logcat capture running,
                    // instead of racing (and losing to) launch timing.
                    CreateUIButton(container->get_transform(), "Dump Diagnostics", [] { Diagnostics::DumpNow(); });
                }

                if (addedToHierarchy) RefreshDropdown();
            }
        );
    }
}
