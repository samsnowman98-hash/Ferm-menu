#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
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

    // TPS-независимое сглаживание (одинаковая плавность на любом TPS, как на 240 TPS)
    float dampAngle(float current, float target, float smoothness, float dt) {
        float diff = normalizeAngle(target - current);
        float factor = 1.0f - std::exp(-smoothness * std::max(dt, 0.0f));
        return current + diff * factor;
    }

    float velocityToAngle(float dx, float dy) {
        if (dx >= 0.0f) {
            return -std::atan2(dy, dx) * kRadToDeg;
        }
        // При движении влево (reverse trigger) спрайт отзеркален по X
        return std::atan2(dy, -dx) * kRadToDeg;
    }
}

class $modify(FermRotateFixPlayer, PlayerObject) {
    struct Fields {
        bool initialized = false;
        CCPoint prevPos = {0.f, 0.f};
        float visualRot = 0.f;
        float targetRot = 0.f;
    };

    void updateRotation(float dt) {
        // Сначала даём GD выполнить родной расчёт поворота
        PlayerObject::updateRotation(dt);

        if (!ModState::get().rotateFixEnabled || !PlayLayer::get()) {
            m_fields->initialized = false;
            return;
        }

        CCPoint pos = this->getPosition();
        float nativeRot = this->getRotation();

        if (!m_fields->initialized) {
            m_fields->prevPos = pos;
            m_fields->visualRot = nativeRot;
            m_fields->targetRot = nativeRot;
            m_fields->initialized = true;
            return;
        }

        float dx = pos.x - m_fields->prevPos.x;
        float dy = pos.y - m_fields->prevPos.y;
        m_fields->prevPos = pos;

        // Рестарт уровня или телепорт-портал — сбрасываем без резкого прокрута
        if (std::abs(dx) > 60.f || std::abs(dy) > 60.f) {
            m_fields->visualRot = nativeRot;
            m_fields->targetRot = nativeRot;
            return;
        }

        // Переводим 60Hz-тики GD в реальные секунды
        float realDt = std::clamp(dt / 60.0f, 0.0001f, 0.05f);
        bool hasMovement = (std::abs(dx) > 0.0001f || std::abs(dy) > 0.0001f);

        // 1. Волна (Wave) — плавный родной поворот как на 240 TPS
        if (m_isDart) {
            if (hasMovement) {
                m_fields->targetRot = velocityToAngle(dx, dy);
            }
            m_fields->visualRot = dampAngle(m_fields->visualRot, m_fields->targetRot, 32.0f, realDt);
            this->setRotation(m_fields->visualRot);
            return;
        }

        // 2. Кораблик (Ship) — мягкий родной наклон по траектории как на 240 TPS
        if (m_isShip) {
            if (hasMovement) {
                m_fields->targetRot = std::clamp(velocityToAngle(dx, dy), -65.0f, 65.0f);
            }
            m_fields->visualRot = dampAngle(m_fields->visualRot, m_fields->targetRot, 20.0f, realDt);
            this->setRotation(m_fields->visualRot);
            return;
        }

        // 3. Шарик (Ball) — родное вращение GD без сбоев при переходах
        if (m_isBall) {
            m_fields->visualRot = nativeRot;
            m_fields->targetRot = nativeRot;
            return;
        }

        // 4. Кубик (Cube) — родное вращение в воздухе + плавное выравнивание на земле как на 240 TPS
        bool isCube = !m_isBird && !m_isRobot && !m_isSpider && !m_isSwing;
        if (isCube) {
            if (m_isOnGround) {
                float snapped = std::round(m_fields->visualRot / 90.0f) * 90.0f;
                m_fields->visualRot = dampAngle(m_fields->visualRot, snapped, 26.0f, realDt);
                this->setRotation(m_fields->visualRot);
            } else {
                m_fields->visualRot = nativeRot;
            }
            m_fields->targetRot = m_fields->visualRot;
            return;
        }

        // Остальные режимы (UFO, Robot, Spider, Swing) — не мешаем родной анимации
        m_fields->visualRot = nativeRot;
        m_fields->targetRot = nativeRot;
    }
};
