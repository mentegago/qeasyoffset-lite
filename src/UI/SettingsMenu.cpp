#include "UI/SettingsMenu.hpp"

#include <algorithm>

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

    void RegisterSettingsMenu() {
        BSML::Register::RegisterSettingsMenu(
            "QEasyOffset Lite",
            [](HMUI::ViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
                if (firstActivation) {
                    auto* container = CreateScrollableSettingsContainer(self->get_transform());

                    auto* title = CreateText(container->get_transform(), "QEasyOffset Lite", {0, 0}, {0, 7});
                    title->set_fontSize(6.0f);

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
                }

                if (addedToHierarchy) RefreshDropdown();
            },
            false
        );
    }
}
