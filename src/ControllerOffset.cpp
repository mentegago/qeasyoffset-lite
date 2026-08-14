#include "ControllerOffset.hpp"

#include "PresetManager.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Object.hpp"
#include "beatsaber-hook/shared/utils/typedefs-wrappers.hpp"

DEFINE_TYPE(QuestLite, ControllerOffset);

using namespace UnityEngine;

namespace QuestLite {
    bool ControllerOffset::get_alternativeHandling() {
        return false;
    }

    Vector3 ControllerOffset::get_leftPositionOffset() {
        return PresetManager::Current().left.position;
    }

    Vector3 ControllerOffset::get_leftRotationOffset() {
        return PresetManager::Current().left.rotationEuler;
    }

    Vector3 ControllerOffset::get_positionOffset() {
        return Vector3::get_zero();
    }

    Vector3 ControllerOffset::get_rightPositionOffset() {
        return PresetManager::Current().right.position;
    }

    Vector3 ControllerOffset::get_rightRotationOffset() {
        return PresetManager::Current().right.rotationEuler;
    }

    Vector3 ControllerOffset::get_rotationOffset() {
        return Vector3::get_zero();
    }

    ControllerOffset* GetControllerOffsetInstance() {
        static SafePtrUnity<ControllerOffset> instance;
        if (instance) return instance.ptr();

        auto* gameObject = GameObject::New_ctor("QuestLiteControllerOffset");
        auto* offset = gameObject->AddComponent<ControllerOffset*>();
        Object::DontDestroyOnLoad(gameObject);
        instance = offset;
        return instance.ptr();
    }
}
