#include "main.hpp"

#include <string>

#include "GlobalNamespace/IVRPlatformHelper.hpp"
#include "GlobalNamespace/Saber.hpp"
#include "GlobalNamespace/VRController.hpp"
#include "PresetManager.hpp"
#include "UI/SettingsMenu.hpp"
#include "UnityEngine/Resources.hpp"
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

  // TEMPORARY diagnostics, investigating why the offset doesn't match PC. Both are bounded,
  // non-recursive checks (no unbounded fan-out into children, no per-node file logging across
  // an entire subtree) - the launch crash this looked like it caused earlier was actually an
  // unrelated IL2CPP-init-ordering bug in PresetManager, now fixed separately.

  // Logs _viewAnchorTransform's baked-in local pose once per hand - a single field read, no
  // traversal. Tells us whether the game's own official per-controller-type profile bakes a
  // non-identity offset into a transform we never touch.
  void DumpAnchorOnce(VRController *self, bool isLeft) {
    static bool loggedLeft = false;
    static bool loggedRight = false;
    bool &logged = isLeft ? loggedLeft : loggedRight;
    if (logged) return;
    logged = true;

    auto anchor = self->____viewAnchorTransform;
    if (!anchor) {
      PaperLogger.info("{} _viewAnchorTransform is null", isLeft ? "Left" : "Right");
      return;
    }
    auto pos = anchor->get_localPosition();
    auto rotEuler = anchor->get_localRotation().get_eulerAngles();
    PaperLogger.info(
        "{} _viewAnchorTransform localPos=({:.3f},{:.3f},{:.3f}) localRotEuler=({:.1f},{:.1f},{:.1f})", isLeft ? "Left" : "Right", pos.x, pos.y, pos.z,
        rotEuler.x, rotEuler.y, rotEuler.z
    );
  }

  // Walks UP a live Saber's ancestor chain (parent, grandparent, ...) - a single linear walk,
  // bounded to 10 hops, no fan-out into children at all - to see whether it's parented under
  // VRController.transform (which we modify) or _viewAnchorTransform (which we don't). Sabers
  // only exist during actual gameplay, not the menu, so this retries (cheaply - it's just an
  // integer check once the attempt budget or success flag is set) for a bounded number of
  // frames rather than scanning the scene forever if no level is ever entered.
  void DumpSaberAncestryOnce() {
    static bool logged = false;
    static int attempts = 0;
    if (logged || attempts > 600) return;
    attempts++;

    bool foundAny = false;
    for (auto &saber : Resources::FindObjectsOfTypeAll<Saber *>()) {
      foundAny = true;
      PaperLogger.info("=== Ancestor chain for Saber '{}' ===", static_cast<std::string>(saber->get_name()));
      Transform *t = saber->get_transform();
      int depth = 0;
      while (t && depth < 10) {
        auto pos = t->get_localPosition();
        auto rotEuler = t->get_localRotation().get_eulerAngles();
        PaperLogger.info(
            "  [{}] {} localPos=({:.3f},{:.3f},{:.3f}) localRotEuler=({:.1f},{:.1f},{:.1f})", depth, static_cast<std::string>(t->get_name()), pos.x, pos.y,
            pos.z, rotEuler.x, rotEuler.y, rotEuler.z
        );
        t = t->get_parent();
        depth++;
      }
    }

    if (foundAny) logged = true;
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
  DumpAnchorOnce(self, isLeft);
  DumpSaberAncestryOnce();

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

  // Must happen after il2cpp_functions::Init() above - see PresetManager::ApplyPersistedSelection().
  QuestLite::PresetManager::ApplyPersistedSelection();

  BSML::Init();
  QuestLite::UI::RegisterMainMenuButton();

  PaperLogger.info("Installing hooks...");
  INSTALL_HOOK(PaperLogger, VRController_Update);
  PaperLogger.info("Installed all hooks!");
}
