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
            auto controllerTransform = controller->get_transform();
            PaperLogger.info(
                "{} VRController gameObject='{}' transformInstanceId={}", isLeft ? "Left" : "Right", static_cast<std::string>(controllerTransform->get_name()),
                controllerTransform->GetInstanceID()
            );

            auto anchor = controller->____viewAnchorTransform;
            if (!anchor) {
                PaperLogger.info("{} _viewAnchorTransform is null", isLeft ? "Left" : "Right");
                return;
            }
            auto pos = anchor->get_localPosition();
            auto rotEuler = anchor->get_localRotation().get_eulerAngles();
            PaperLogger.info(
                "{} _viewAnchorTransform instanceId={} localPos=({:.3f},{:.3f},{:.3f}) localRotEuler=({:.1f},{:.1f},{:.1f})", isLeft ? "Left" : "Right",
                anchor->GetInstanceID(), pos.x, pos.y, pos.z, rotEuler.x, rotEuler.y, rotEuler.z
            );
        }

        // A single linear walk up (parent, grandparent, ...), bounded to 10 hops - no fan-out
        // into children at all. Logs each ancestor's Transform InstanceID alongside its name so
        // it can be directly matched against a VRController/_viewAnchorTransform InstanceID
        // dumped separately - name matches alone ("RightHand") aren't proof of being the same
        // GameObject.
        void DumpAncestry(Saber *saber) {
            PaperLogger.info("=== Ancestor chain for Saber '{}' ===", static_cast<std::string>(saber->get_name()));
            Transform *t = saber->get_transform();
            int depth = 0;
            while (t && depth < 10) {
                auto pos = t->get_localPosition();
                auto rotEuler = t->get_localRotation().get_eulerAngles();
                PaperLogger.info(
                    "  [{}] {} instanceId={} localPos=({:.3f},{:.3f},{:.3f}) localRotEuler=({:.1f},{:.1f},{:.1f})", depth,
                    static_cast<std::string>(t->get_name()), t->GetInstanceID(), pos.x, pos.y, pos.z, rotEuler.x, rotEuler.y, rotEuler.z
                );
                t = t->get_parent();
                depth++;
            }
        }

        void DumpControllers() {
            bool foundController = false;
            for (auto &controller : Resources::FindObjectsOfTypeAll<VRController *>()) {
                foundController = true;
                DumpAnchor(controller, controller->____node == XR::XRNode::LeftHand);
            }
            if (!foundController) PaperLogger.info("No VRController found");
        }
    }

    void DumpNow() {
        PaperLogger.info("=== QuestLite::Diagnostics::DumpNow ===");

        DumpControllers();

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

        if (foundAny) {
            // Dumped at the same instant, so its InstanceIDs can be directly matched against
            // whatever showed up in the ancestor chain above.
            DumpControllers();
            logged = true;
        }
    }

    void LogAppliedOffsetPeriodically(
        bool isLeft, std::string const &gameObjectName, UnityEngine::Vector3 trackedPos, UnityEngine::Vector3 trackedRotEuler,
        UnityEngine::Vector3 offsetPosition, UnityEngine::Vector3 offsetRotationEuler, UnityEngine::Vector3 finalWorldPos,
        UnityEngine::Vector3 finalWorldRotEuler
    ) {
        if (gameObjectName != "RightHand" && gameObjectName != "LeftHand") return;

        static int leftCounter = 0;
        static int rightCounter = 0;
        int &counter = isLeft ? leftCounter : rightCounter;
        if ((++counter % 90) != 0) return;  // roughly once a second at 90Hz

        PaperLogger.info(
            "{} ({}) tracked=({:.4f},{:.4f},{:.4f}) trackedRotEuler=({:.2f},{:.2f},{:.2f}) offsetPos=({:.4f},{:.4f},{:.4f}) "
            "offsetRotEuler=({:.2f},{:.2f},{:.2f}) -> finalWorldPos=({:.4f},{:.4f},{:.4f}) finalWorldRotEuler=({:.2f},{:.2f},{:.2f})",
            isLeft ? "Left" : "Right", gameObjectName, trackedPos.x, trackedPos.y, trackedPos.z, trackedRotEuler.x, trackedRotEuler.y, trackedRotEuler.z,
            offsetPosition.x, offsetPosition.y, offsetPosition.z, offsetRotationEuler.x, offsetRotationEuler.y, offsetRotationEuler.z, finalWorldPos.x,
            finalWorldPos.y, finalWorldPos.z, finalWorldRotEuler.x, finalWorldRotEuler.y, finalWorldRotEuler.z
        );
    }
}
