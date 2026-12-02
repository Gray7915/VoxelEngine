#pragma once
#include "ECS/System.hpp"
#include "ECS/Coordinator.hpp"
#include "utils/types.hpp"
#include <chrono>
namespace lve
{
    class MovementSystem : public System {
      public:
        void Update(float deltaTime);
        void UpdateCamera();
        bool releaseSpace = false;
        std::chrono::steady_clock::time_point lastJumpPress{};
        float m_smoothedDt = 0.016f;
    };
} // namespace lve
