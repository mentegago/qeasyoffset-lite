#include "main.hpp"

#include <string>

#include "Diagnostics.hpp"
#include "GlobalNamespace/IVRPlatformHelper.hpp"
#include "GlobalNamespace/VRController.hpp"
#include "PresetManager.hpp"
#include "UI/SettingsMenu.hpp"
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

namespace {
  const Vector3 kDefaultLeftPosition(-0.2f, 0.05f, 0.0f);
  const Vector3 kDefaultRightPosition(0.2f, 0.05f, 0.0f);
}

// A 1-to-1 port of EasyOffset PC's own Harmony patch on this exact method
// (VRControllerUpdatePatch.cs + TransformUtils.AdjustControllerTransform - confirmed via
// ILSpy against both the GitHub source and the shipped EasyOffset.dll). Vanilla
// VRController.Update() just writes the raw tracked pose to `transform` and does nothing
// else; the offset applied via TryGetControllerOffset()/UpdateAnchorOffsetPose() lands on
// a *different*, child transform (_viewAnchorTransform) that the game only refreshes on
// rare events, not every frame - which is why routing through it didn't match PC and
// didn't update live. Replacing Update() entirely applies our offset to the exact same
// `transform` PC modifies, every single frame, exactly like PC does.
MAKE_HOOK_MATCH(VRController_Update, &VRController::Update, void, VRController *self) {
  QuestLite::Diagnostics::TryDumpSaberAncestryAutomatically();

  if (!QuestLite::getModConfig().enabled.GetValue()) {
    VRController_Update(self);
    return;
  }

  bool isLeft = self->____node == XR::XRNode::LeftHand;

  Vector3 pos;
  Quaternion rot;
  bool poseValid = self->____vrPlatformHelper->GetNodePose(self->____node, self->____nodeIdx, pos, rot);
  if (poseValid) {
    self->____lastTrackedPosition = pos;
    self->____lastTrackedRotation = rot;
  } else {
    pos = Vector3::op_Inequality(self->____lastTrackedPosition, Vector3::get_zero())
              ? self->____lastTrackedPosition
              : (isLeft ? kDefaultLeftPosition : kDefaultRightPosition);
    rot = Quaternion::op_Inequality(self->____lastTrackedRotation, Quaternion::get_identity()) ? self->____lastTrackedRotation : Quaternion::get_identity();
  }

  auto transform = self->get_transform();
  transform->SetLocalPositionAndRotation(pos, rot);

  auto const &offsets = QuestLite::PresetManager::Current();
  auto const &hand = isLeft ? offsets.left : offsets.right;

  // Manual per-hand nudge, layered on top of the preset's own offset rather than replacing
  // it - stored in centimeters in config (matching how the preset file itself expresses
  // positions), converted to meters here.
  auto &config = QuestLite::getModConfig();
  Vector3 manualAdjustmentCm = isLeft ? Vector3(config.leftAdjustX.GetValue(), config.leftAdjustY.GetValue(), config.leftAdjustZ.GetValue())
                                      : Vector3(config.rightAdjustX.GetValue(), config.rightAdjustY.GetValue(), config.rightAdjustZ.GetValue());
  Vector3 manualAdjustment = Vector3::op_Multiply(manualAdjustmentCm, 0.01f);

  transform->Translate(Vector3::op_Addition(hand.position, manualAdjustment));
  transform->set_rotation(Quaternion::op_Multiply(transform->get_rotation(), Quaternion::Euler(hand.rotationEuler)));

  QuestLite::Diagnostics::LogAppliedOffsetPeriodically(
      isLeft, static_cast<std::string>(transform->get_name()), pos, rot.get_eulerAngles(), hand.position, hand.rotationEuler, transform->get_position(),
      transform->get_rotation().get_eulerAngles()
  );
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

  // Must happen after il2cpp_functions::Init() above - see PresetManager::ApplyPersistedSelection().
  QuestLite::PresetManager::ApplyPersistedSelection();

  BSML::Init();
  QuestLite::UI::RegisterMainMenuButton();

  PaperLogger.info("Installing hooks...");
  INSTALL_HOOK(PaperLogger, VRController_Update);
  PaperLogger.info("Installed all hooks!");
}
