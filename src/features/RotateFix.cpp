#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <cmath>
#include "../state/ModState.hpp"

using namespace geode::prelude;

namespace {
    constexpr float kRadToDeg = 180.0f / 3.14159265358979323846f;

    float normalizeAngle(float angle) {
        while (angle > 180.0f) angle -= 360.0f;
        while (angle < -180.0f) angle += 360.0f;
        return angle;
    }

    float dampAngle(float current, float target, float speed, float dt) {
        float diff = normalizeAngle(target - current);
        float factor = 1.0f - std::exp(-speed * std::max(dt, 0.0f));
        return current + diff * factor;
    }
}

class $modify(FermRotateFixPlayer, PlayerObject) {
    struct Fields {
        bool initialized = false;
        CCPoint prevPos = {0.f, 0.f};
        float visualRot = 0.f;
    };

    void updateRotation(float dt) {
        PlayerObject::updateRotation(dt);

        if (!ModState::get().rotateFixEnabled) {
            m_fields->initialized = false;
            return;
        }

        // В редакторе/превью без PlayLayer не вмешиваемся
        if (!PlayLayer::get()) {
            m_fields->initialized = false;
            return;
        }

        auto& f = *m_fields;
        CCPoint pos = this->getPosition();

        if (!f.initialized) {
            f.prevPos = pos;
            f.visualRot = this->getRotation();
            f.initialized = true;
            return;
        }

        float dx = pos.x - f.prevPos.x;
        float dy = pos.y - f.prevPos.y;
        f.prevPos = pos;

        // Если игрок телепортировался (рестарт/портал), сбрасываем сглаживание
        if (std::abs(dx) > 60.f || std::abs(dy) > 60.f) {
            f.visualRot = this->getRotation();
            return;
        }

        // В GD dt внутри updateRotation часто приходит в тиках 60Hz (dt / 60 = секунды)
        float realDt = std::clamp(dt / 60.0f, 0.0001f, 0.1f);

        // 1. Волна (Wave) — точный угол по вектору движения
        if (m_isDart) {
            if (std::abs(dx) > 0.0001f || std::abs(dy) > 0.0001f) {
                float angle = -std::atan2(dy, dx) * kRadToDeg;
                f.visualRot = angle;
                this->setRotation(angle);
            }
            return;
        }

        // 2. Кораблик (Ship) — TPS-независимое плавное выравнивание по траектории
        if (m_isShip) {
            if (std::abs(dx) > 0.0001f || std::abs(dy) > 0.0001f) {
                float targetAngle = -std::atan2(dy, dx) * kRadToDeg;
                f.visualRot = dampAngle(f.visualRot, targetAngle, 18.0f, realDt);
                this->setRotation(f.visualRot);
            }
            return;
        }

        // 3. Шарик (Ball) — плавное вращение строго от пройденной дистанции/времени
        if (m_isBall) {
            float dir = m_isUpsideDown ? -1.0f : 1.0f;
            float dist = std::abs(dx) > 0.0001f ? std::abs(dx) : (311.0f * realDt);
            f.visualRot += dir * (dist / 15.0f) * kRadToDeg;
            this->setRotation(f.visualRot);
            return;
        }

        // 4. Кубик (Cube) — стабильная скорость вращения в воздухе и плавный снап к 90° на земле
        bool isCube = !m_isBird && !m_isRobot && !m_isSpider && !m_isSwing;
        if (isCube) {
            if (m_isOnGround) {
                float snapped = std::round(f.visualRot / 90.0f) * 90.0f;
                f.visualRot = dampAngle(f.visualRot, snapped, 22.0f, realDt);
            } else {
                float dir = m_isUpsideDown ? -1.0f : 1.0f;
                f.visualRot += dir * 415.0f * realDt;
            }
            this->setRotation(f.visualRot);
        }
    }
};
