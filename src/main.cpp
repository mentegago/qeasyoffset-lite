#include "main.hpp"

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
  // Throttled diagnostic logging - once every ~120 calls per node (roughly once every
  // couple seconds at 60-90Hz) so we can see, from a real device log, whether this hook is
  // firing at all, what it reads as "enabled", and what it's actually computing/applying.
  static int leftLogCounter = 0;
  static int rightLogCounter = 0;
  bool isLeft = self->____node == XR::XRNode::LeftHand;
  int &logCounter = isLeft ? leftLogCounter : rightLogCounter;
  bool shouldLog = (++logCounter % 120) == 1;

  bool enabled = QuestLite::getModConfig().enabled.GetValue();

  if (shouldLog) {
    PaperLogger.info("VRController_Update hook fired: node={} enabled={}", isLeft ? "Left" : "Right", enabled);
  }

  if (!enabled) {
    VRController_Update(self);
    return;
  }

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

  transform->Translate(hand.position);
  transform->set_rotation(Quaternion::op_Multiply(transform->get_rotation(), Quaternion::Euler(hand.rotationEuler)));

  if (shouldLog) {
    auto finalPos = transform->get_position();
    PaperLogger.info(
        "  tracked pos=({:.3f},{:.3f},{:.3f}) offset.position=({:.3f},{:.3f},{:.3f}) offset.rotationEuler=({:.1f},{:.1f},{:.1f}) -> final "
        "world pos=({:.3f},{:.3f},{:.3f})",
        pos.x, pos.y, pos.z, hand.position.x, hand.position.y, hand.position.z, hand.rotationEuler.x, hand.rotationEuler.y, hand.rotationEuler.z,
        finalPos.x, finalPos.y, finalPos.z
    );
  }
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
  INSTALL_HOOK(PaperLogger, VRController_Update);
  PaperLogger.info("Installed all hooks!");
}
