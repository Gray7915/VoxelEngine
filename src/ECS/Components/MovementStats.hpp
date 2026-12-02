#pragma once

struct MovementStats {
    float moveSpeed = 1.5f;
    float fallMoveSpeed = 2.5f; //
    float lookSpeed = 1.5f;
    float mouseSensitivity = 0.01f;
    float drag = 0.8;
    float decelleration = 0.5;

    float groundFriction = 0.6f;
    float airFriction = 0.95f;
    float groundAcceleration = 20.0f;
    float airAcceleration = 20.0f;
    float jumpForce = 6.1f;

    bool flying = false;
};
