#include "main.hpp"

#include "ControllerOffset.hpp"
#include "GlobalNamespace/VRController.hpp"
#include "PresetManager.hpp"
#include "UI/SettingsMenu.hpp"
#include "UnityEngine/Pose.hpp"
#include "bsml/shared/BSML.hpp"
#include "custom-types/shared/register.hpp"
#include "scotland2/shared/modloader.h"

using namespace GlobalNamespace;
using namespace UnityEngine;

modloader::ModInfo modInfo{MOD_ID, VERSION, 0};
// Stores the ID and version of our mod, and is sent to
// the modloader upon startup

// Loads the config from disk using our modInfo, then returns it for use
// other config tools such as config-utils don't use this config, so it can be
// removed if those are in use
Configuration &getConfig() {
  static Configuration config(modInfo);
  return config;
}

// Hooks the same extension point Beat Saber itself uses for per-hand controller offsets
// (see EasyOffset/investigation/04-easyoffsetlite-plan.md). Deliberately does NOT go
// through the game's own composition logic (VRController's private static
// TryGetControllerOffset overload) - that path adds our offset on top of
// vrPlatformHelper.TryGetPoseOffsetForNode()'s own baseline and mirrors the whole result
// for the left hand, neither of which EasyOffset PC's math accounts for. Instead this sets
// the exact same absolute pose EasyOffset PC would apply directly to the raw tracked
// transform: pivotPosition + rotation * (0,0,zOffset), fully replacing whatever the base
// game/official offset would have been for that hand.
MAKE_HOOK_MATCH(
    VRController_TryGetControllerOffset,
    static_cast<bool (VRController::*)(::ByRef<Pose>)>(&VRController::TryGetControllerOffset),
    bool,
    VRController *self,
    ::ByRef<Pose> poseOffset
) {
  if (!QuestLite::getModConfig().enabled.GetValue()) {
    return VRController_TryGetControllerOffset(self, poseOffset);
  }

  auto const &offsets = QuestLite::PresetManager::Current();
  auto const &hand = (self->____node == XR::XRNode::LeftHand) ? offsets.left : offsets.right;

  *poseOffset = Pose(hand.position, Quaternion::Euler(hand.rotationEuler));
  return true;
}

// Called at the early stages of game loading
MOD_EXTERN_FUNC void setup(CModInfo *info) noexcept {
  *info = modInfo.to_c();

  getConfig().Load();
  QuestLite::PresetManager::Init();

  // File logging
  Paper::Logger::RegisterFileContextId(PaperLogger.tag);

  PaperLogger.info("Completed setup!");
}

// Called later on in the game loading - a good time to install function hooks
MOD_EXTERN_FUNC void late_load() noexcept {
  il2cpp_functions::Init();
  custom_types::Register::AutoRegister();

  BSML::Init();
  QuestLite::UI::RegisterMainMenuButton();

  PaperLogger.info("Installing hooks...");
  INSTALL_HOOK(PaperLogger, VRController_TryGetControllerOffset);
  PaperLogger.info("Installed all hooks!");
}
