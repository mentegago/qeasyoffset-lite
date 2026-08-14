#include "main.hpp"

#include <string>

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

  // TEMPORARY diagnostic: dumps VRController's transform hierarchy once per hand, so we can
  // see (a) whether _viewAnchorTransform carries a non-identity baseline offset from the
  // game's own official per-controller-type profile, which our hook never touches, and
  // (b) where the actual saber render model is parented (directly under VRController's
  // transform, which we DO modify, or under _viewAnchorTransform, which we don't) - either
  // of which would explain a large discrepancy vs PC without any bug in the offset math itself.
  void DumpHierarchy(Transform *transform, int depth, int maxDepth) {
    if (!transform || depth > maxDepth) return;
    auto localPos = transform->get_localPosition();
    auto localRotEuler = transform->get_localRotation().get_eulerAngles();
    std::string indent(static_cast<size_t>(depth) * 2, ' ');
    PaperLogger.info(
        "{}{} localPos=({:.3f},{:.3f},{:.3f}) localRotEuler=({:.1f},{:.1f},{:.1f})", indent, static_cast<std::string>(transform->get_name()), localPos.x,
        localPos.y, localPos.z, localRotEuler.x, localRotEuler.y, localRotEuler.z
    );
    int childCount = transform->GetChildCount();
    for (int i = 0; i < childCount; i++) {
      DumpHierarchy(transform->GetChild(i), depth + 1, maxDepth);
    }
  }

  void DumpControllerOnce(VRController *self, bool isLeft) {
    static bool loggedLeft = false;
    static bool loggedRight = false;
    bool &logged = isLeft ? loggedLeft : loggedRight;
    if (logged) return;
    logged = true;

    PaperLogger.info("=== Hierarchy dump for {} VRController ===", isLeft ? "Left" : "Right");
    auto anchor = self->____viewAnchorTransform;
    if (anchor) {
      auto anchorPos = anchor->get_localPosition();
      auto anchorRotEuler = anchor->get_localRotation().get_eulerAngles();
      PaperLogger.info(
          "_viewAnchorTransform localPos=({:.3f},{:.3f},{:.3f}) localRotEuler=({:.1f},{:.1f},{:.1f})", anchorPos.x, anchorPos.y, anchorPos.z,
          anchorRotEuler.x, anchorRotEuler.y, anchorRotEuler.z
      );
    } else {
      PaperLogger.info("_viewAnchorTransform is null");
    }
    DumpHierarchy(self->get_transform(), 0, 6);
  }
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
  if (!QuestLite::getModConfig().enabled.GetValue()) {
    VRController_Update(self);
    return;
  }

  bool isLeft = self->____node == XR::XRNode::LeftHand;
  DumpControllerOnce(self, isLeft);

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
