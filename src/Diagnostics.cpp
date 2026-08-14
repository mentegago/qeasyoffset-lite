#include "Diagnostics.hpp"

#include <string>

#include "GlobalNamespace/Saber.hpp"
#include "GlobalNamespace/VRController.hpp"
#include "UnityEngine/Resources.hpp"
#include "UnityEngine/Transform.hpp"
#include "main.hpp"

using namespace GlobalNamespace;
using namespace UnityEngine;

namespace QuestLite::Diagnostics {
    namespace {
        void DumpAnchor(VRController *controller, bool isLeft) {
            auto anchor = controller->____viewAnchorTransform;
            if (!anchor) {
                PaperLogger.info("{} _viewAnchorTransform is null", isLeft ? "Left" : "Right");
                return;
            }
            auto pos = anchor->get_localPosition();
            auto rotEuler = anchor->get_localRotation().get_eulerAngles();
            PaperLogger.info(
                "{} _viewAnchorTransform localPos=({:.3f},{:.3f},{:.3f}) localRotEuler=({:.1f},{:.1f},{:.1f})", isLeft ? "Left" : "Right", pos.x, pos.y,
                pos.z, rotEuler.x, rotEuler.y, rotEuler.z
            );
        }

        // A single linear walk up (parent, grandparent, ...), bounded to 10 hops - no fan-out
        // into children at all.
        void DumpAncestry(Saber *saber) {
            PaperLogger.info("=== Ancestor chain for Saber '{}' ===", static_cast<std::string>(saber->get_name()));
            Transform *t = saber->get_transform();
            int depth = 0;
            while (t && depth < 10) {
                auto pos = t->get_localPosition();
                auto rotEuler = t->get_localRotation().get_eulerAngles();
                PaperLogger.info(
                    "  [{}] {} localPos=({:.3f},{:.3f},{:.3f}) localRotEuler=({:.1f},{:.1f},{:.1f})", depth, static_cast<std::string>(t->get_name()), pos.x,
                    pos.y, pos.z, rotEuler.x, rotEuler.y, rotEuler.z
                );
                t = t->get_parent();
                depth++;
            }
        }
    }

    void DumpNow() {
        PaperLogger.info("=== QuestLite::Diagnostics::DumpNow ===");

        bool foundController = false;
        for (auto &controller : Resources::FindObjectsOfTypeAll<VRController *>()) {
            foundController = true;
            DumpAnchor(controller, controller->____node == XR::XRNode::LeftHand);
        }
        if (!foundController) PaperLogger.info("No VRController found");

        bool foundSaber = false;
        for (auto &saber : Resources::FindObjectsOfTypeAll<Saber *>()) {
            foundSaber = true;
            DumpAncestry(saber);
        }
        if (!foundSaber) PaperLogger.info("No Saber found (not in a level?)");
    }

    void TryDumpSaberAncestryAutomatically() {
        static bool logged = false;
        static int frameCounter = 0;
        if (logged) return;
        // Only actually scan roughly a few times a second (not every single call) - the check
        // above is nearly free, but Resources::FindObjectsOfTypeAll is a real scene scan and
        // running it at full per-hand Update() frequency indefinitely (however long it takes
        // to navigate to a level) could itself cause a hitch.
        if ((++frameCounter % 30) != 0) return;

        bool foundAny = false;
        for (auto &saber : Resources::FindObjectsOfTypeAll<Saber *>()) {
            foundAny = true;
            DumpAncestry(saber);
        }

        if (foundAny) logged = true;
    }
}
