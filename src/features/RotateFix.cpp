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

        if (!PlayLayer::get()) {
            m_fields->initialized = false;
            return;
        }

        CCPoint pos = this->getPosition();

        if (!m_fields->initialized) {
            m_fields->prevPos = pos;
            m_fields->visualRot = this->getRotation();
            m_fields->initialized = true;
            return;
        }

        float dx = pos.x - m_fields->prevPos.x;
        float dy = pos.y - m_fields->prevPos.y;
        m_fields->prevPos = pos;

        if (std::abs(dx) > 60.f || std::abs(dy) > 60.f) {
            m_fields->visualRot = this->getRotation();
            return;
        }

        float realDt = std::clamp(dt / 60.0f, 0.0001f, 0.1f);

        // 1. Волна (Wave)
        if (m_isDart) {
            if (std::abs(dx) > 0.0001f || std::abs(dy) > 0.0001f) {
                float angle = -std::atan2(dy, dx) * kRadToDeg;
                m_fields->visualRot = angle;
                this->setRotation(angle);
            }
            return;
        }

        // 2. Кораблик (Ship)
        if (m_isShip) {
            if (std::abs(dx) > 0.0001f || std::abs(dy) > 0.0001f) {
                float targetAngle = -std::atan2(dy, dx) * kRadToDeg;
                m_fields->visualRot = dampAngle(m_fields->visualRot, targetAngle, 18.0f, realDt);
                this->setRotation(m_fields->visualRot);
            }
            return;
        }

        // 3. Шарик (Ball)
        if (m_isBall) {
            float dir = m_isUpsideDown ? -1.0f : 1.0f;
            float dist = std::abs(dx) > 0.0001f ? std::abs(dx) : (311.0f * realDt);
            m_fields->visualRot += dir * (dist / 15.0f) * kRadToDeg;
            this->setRotation(m_fields->visualRot);
            return;
        }

        // 4. Кубик (Cube)
        bool isCube = !m_isBird && !m_isRobot && !m_isSpider && !m_isSwing;
        if (isCube) {
            if (m_isOnGround) {
                float snapped = std::round(m_fields->visualRot / 90.0f) * 90.0f;
                m_fields->visualRot = dampAngle(m_fields->visualRot, snapped, 22.0f, realDt);
            } else {
                float dir = m_isUpsideDown ? -1.0f : 1.0f;
                m_fields->visualRot += dir * 415.0f * realDt;
            }
            this->setRotation(m_fields->visualRot);
        }
    }
};
