#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace {

constexpr int RETRO_W = 400;
constexpr int RETRO_H = 240;
constexpr int WIN_W   = 1000;
constexpr int WIN_H   = 600;
constexpr float WORLD_HALF_SIZE = 140.0f;

struct Tree {
    Vector3 pos;
    float trunkRadius;
    float trunkHeight;
    float foliageRadius;
    Color trunkColor;
    Color foliageColor;
};

struct Car {
    Vector3 pos = { 0.0f, 0.0f, 0.0f };
    float yaw = 0.0f;          // radians, 0 looks along -Z
    float speed = 0.0f;        // units/sec
    float steerAngle = 0.0f;   // visual & turning steer (-1..1)
    float turboFuel = 100.0f;  // 0..100
    bool turboActive = false;
    bool driverInside = true;
};

struct PlayerOnFoot {
    Vector3 pos = { 0.0f, 0.0f, 3.0f };
    float yaw = 0.0f;
    float speed = 6.5f;
};

float WrapAngle(float angle) {
    while (angle > PI) angle -= 2.0f * PI;
    while (angle < -PI) angle += 2.0f * PI;
    return angle;
}

std::vector<Tree> GenerateForest() {
    std::vector<Tree> trees;
    SetRandomSeed(1980);

    const Color foliagePalette[] = {
        Color{ 24, 92, 42, 255 },
        Color{ 34, 110, 48, 255 },
        Color{ 48, 124, 52, 255 },
        Color{ 20, 76, 38, 255 }
    };
    const Color trunkPalette[] = {
        Color{ 92, 58, 33, 255 },
        Color{ 108, 70, 40, 255 },
        Color{ 78, 48, 28, 255 }
    };

    for (int i = 0; i < 160; ++i) {
        float x = static_cast<float>(GetRandomValue(static_cast<int>(-WORLD_HALF_SIZE + 8),
                                                       static_cast<int>(WORLD_HALF_SIZE - 8)));
        float z = static_cast<float>(GetRandomValue(static_cast<int>(-WORLD_HALF_SIZE + 8),
                                                       static_cast<int>(WORLD_HALF_SIZE - 8)));

        // Keep a small starting clearing around the car
        if (std::hypot(x, z) < 12.0f) continue;

        float trunkR = static_cast<float>(GetRandomValue(35, 65)) / 100.0f;
        float trunkH = static_cast<float>(GetRandomValue(25, 45)) / 10.0f;
        float foliageR = static_cast<float>(GetRandomValue(16, 28)) / 10.0f;

        Tree t{};
        t.pos = { x, 0.0f, z };
        t.trunkRadius = trunkR;
        t.trunkHeight = trunkH;
        t.foliageRadius = foliageR;
        t.trunkColor = trunkPalette[GetRandomValue(0, 2)];
        t.foliageColor = foliagePalette[GetRandomValue(0, 3)];
        trees.push_back(t);
    }
    return trees;
}

void DrawTree1980(const Tree& t) {
    // Trunk
    DrawCylinder(t.pos, t.trunkRadius * 0.85f, t.trunkRadius, t.trunkHeight, 7, t.trunkColor);

    // Tiered 1980s low-poly cones
    float baseY = t.trunkHeight;
    DrawCylinder(Vector3{ t.pos.x, baseY, t.pos.z }, t.foliageRadius, 0.15f, t.foliageRadius * 1.6f, 7, t.foliageColor);

    Color upperTint = {
        static_cast<unsigned char>(std::min(255, t.foliageColor.r + 14)),
        static_cast<unsigned char>(std::min(255, t.foliageColor.g + 16)),
        static_cast<unsigned char>(std::min(255, t.foliageColor.b + 10)),
        255
    };
    DrawCylinder(Vector3{ t.pos.x, baseY + t.foliageRadius * 0.85f, t.pos.z },
                 t.foliageRadius * 0.72f, 0.1f, t.foliageRadius * 1.3f, 7, upperTint);
}

void DrawCarExterior1980(const Car& car) {
    rlPushMatrix();
    rlTranslatef(car.pos.x, car.pos.y, car.pos.z);
    rlRotatef(car.yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);

    // Lower chassis (wedge / rally coupe style)
    Color bodyColor = car.turboActive ? Color{ 255, 110, 35, 255 } : Color{ 215, 48, 48, 255 };
    DrawCube(Vector3{ 0.0f, 0.55f, 0.0f }, 1.9f, 0.65f, 4.0f, bodyColor);

    // Cabin / greenhouse
    DrawCube(Vector3{ 0.0f, 1.08f, 0.15f }, 1.6f, 0.52f, 1.9f, Color{ 45, 58, 74, 255 });

    // Front & rear bumpers
    DrawCube(Vector3{ 0.0f, 0.35f, -2.08f }, 1.95f, 0.28f, 0.22f, Color{ 195, 200, 210, 255 });
    DrawCube(Vector3{ 0.0f, 0.35f, 2.08f }, 1.95f, 0.28f, 0.22f, Color{ 195, 200, 210, 255 });

    // Headlights & taillights
    DrawCube(Vector3{ -0.65f, 0.62f, -2.02f }, 0.35f, 0.2f, 0.08f, YELLOW);
    DrawCube(Vector3{  0.65f, 0.62f, -2.02f }, 0.35f, 0.2f, 0.08f, YELLOW);
    DrawCube(Vector3{ -0.65f, 0.62f,  2.02f }, 0.35f, 0.2f, 0.08f, RED);
    DrawCube(Vector3{  0.65f, 0.62f,  2.02f }, 0.35f, 0.2f, 0.08f, RED);

    // Wheels (front wheels pivot with steerAngle)
    const Vector3 wheelOffsets[4] = {
        { -1.02f, 0.38f, -1.25f },
        {  1.02f, 0.38f, -1.25f },
        { -1.02f, 0.38f,  1.25f },
        {  1.02f, 0.38f,  1.25f }
    };
    for (int i = 0; i < 4; ++i) {
        rlPushMatrix();
        rlTranslatef(wheelOffsets[i].x, wheelOffsets[i].y, wheelOffsets[i].z);
        if (i < 2) {
            rlRotatef(-car.steerAngle * 28.0f, 0.0f, 1.0f, 0.0f);
        }
        rlRotatef(90.0f, 0.0f, 0.0f, 1.0f);
        DrawCylinder(Vector3{ 0.0f, 0.0f, 0.0f }, 0.38f, 0.38f, 0.26f, 10, Color{ 28, 28, 32, 255 });
        rlPopMatrix();
    }

    rlPopMatrix();
}

void DrawSteeringWheelHUD(float steerAngle, bool turboActive) {
    // Drawn in 2D retro screen space at bottom-center when driving in cockpit view
    float cx = RETRO_W * 0.5f;
    float cy = RETRO_H - 22.0f;
    float radius = 34.0f;
    float wheelRot = -steerAngle * 1.15f; // radians

    // Dashboard bar
    DrawRectangle(0, RETRO_H - 28, RETRO_W, 28, Color{ 24, 26, 32, 255 });
    DrawRectangleLines(0, RETRO_H - 28, RETRO_W, 28, Color{ 90, 98, 112, 255 });

    // Outer wheel ring (segmented 1980s style)
    const int segments = 24;
    Color rimColor = turboActive ? ORANGE : Color{ 210, 215, 225, 255 };
    for (int i = 0; i < segments; ++i) {
        float a1 = (2.0f * PI * i) / segments + wheelRot;
        float a2 = (2.0f * PI * (i + 1)) / segments + wheelRot;
        Vector2 p1 = { cx + std::cos(a1) * radius, cy + std::sin(a1) * radius };
        Vector2 p2 = { cx + std::cos(a2) * radius, cy + std::sin(a2) * radius };
        DrawLineEx(p1, p2, 4.0f, rimColor);
    }

    // Center hub & 3 spokes
    DrawCircleV(Vector2{ cx, cy }, 7.0f, Color{ 55, 60, 70, 255 });
    for (int s = 0; s < 3; ++s) {
        float spokeAngle = wheelRot + PI * 0.5f + (2.0f * PI * s) / 3.0f;
        Vector2 endPt = { cx + std::cos(spokeAngle) * (radius - 2.0f),
                          cy + std::sin(spokeAngle) * (radius - 2.0f) };
        DrawLineEx(Vector2{ cx, cy }, endPt, 3.0f, Color{ 165, 172, 185, 255 });
    }
}

void ResolveTreeCollisions(Vector3& pos, float entityRadius, const std::vector<Tree>& trees, float* outSpeed = nullptr) {
    for (const auto& t : trees) {
        float dx = pos.x - t.pos.x;
        float dz = pos.z - t.pos.z;
        float dist = std::hypot(dx, dz);
        float minDist = t.trunkRadius + entityRadius;
        if (dist < minDist && dist > 0.0001f) {
            float push = minDist - dist;
            pos.x += (dx / dist) * push;
            pos.z += (dz / dist) * push;
            if (outSpeed) {
                *outSpeed *= 0.45f;
            }
        }
    }

    // Keep inside forest boundary
    pos.x = std::clamp(pos.x, -WORLD_HALF_SIZE + 2.0f, WORLD_HALF_SIZE - 2.0f);
    pos.z = std::clamp(pos.z, -WORLD_HALF_SIZE + 2.0f, WORLD_HALF_SIZE - 2.0f);
}

} // namespace

int main() {
    InitWindow(WIN_W, WIN_H, "1980 Forest Rally - C++ / raylib");
    SetTargetFPS(60);

    RenderTexture2D retroTarget = LoadRenderTexture(RETRO_W, RETRO_H);
    SetTextureFilter(retroTarget.texture, TEXTURE_FILTER_POINT);

    std::vector<Tree> forest = GenerateForest();
    Car car;
    PlayerOnFoot player;
    bool cockpitView = true;

    Camera3D camera{};
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 58.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // Toggle exit/enter car with E
        if (IsKeyPressed(KEY_E)) {
            if (car.driverInside) {
                // Exit to left side of car
                float leftX = car.pos.x - std::cos(car.yaw) * 1.8f;
                float leftZ = car.pos.z + std::sin(car.yaw) * 1.8f;
                player.pos = { leftX, 0.0f, leftZ };
                player.yaw = car.yaw;
                car.driverInside = false;
                car.turboActive = false;
            } else {
                float distToCar = std::hypot(player.pos.x - car.pos.x, player.pos.z - car.pos.z);
                if (distToCar < 3.6f) {
                    car.driverInside = true;
                }
            }
        }

        if (IsKeyPressed(KEY_V)) {
            cockpitView = !cockpitView;
        }

        if (car.driverInside) {
            float throttle = 0.0f;
            if (IsKeyDown(KEY_W)) throttle += 1.0f;
            if (IsKeyDown(KEY_S)) throttle -= 1.0f;

            float steerInput = 0.0f;
            if (IsKeyDown(KEY_A)) steerInput += 1.0f;
            if (IsKeyDown(KEY_D)) steerInput -= 1.0f;

            // Smooth steering wheel response
            float targetSteer = steerInput;
            float steerSpeed = (std::fabs(steerInput) > 0.01f) ? 6.5f : 8.0f;
            car.steerAngle += (targetSteer - car.steerAngle) * std::min(1.0f, steerSpeed * dt);

            // Turbo boost with Left Shift
            bool wantsTurbo = IsKeyDown(KEY_LEFT_SHIFT) && throttle > 0.0f && car.turboFuel > 1.0f;
            car.turboActive = wantsTurbo;
            if (car.turboActive) {
                car.turboFuel = std::max(0.0f, car.turboFuel - 34.0f * dt);
            } else {
                car.turboFuel = std::min(100.0f, car.turboFuel + 16.0f * dt);
            }

            float accel = car.turboActive ? 34.0f : 18.0f;
            float maxSpeed = car.turboActive ? 42.0f : 24.0f;

            if (throttle > 0.0f) {
                car.speed += accel * dt;
            } else if (throttle < 0.0f) {
                car.speed -= (car.speed > 0.5f ? 28.0f : 12.0f) * dt;
            } else {
                // Rolling drag
                car.speed *= std::pow(0.25f, dt);
                if (std::fabs(car.speed) < 0.05f) car.speed = 0.0f;
            }

            car.speed = std::clamp(car.speed, -10.0f, maxSpeed);

            // Turn only when moving
            float turnFactor = std::clamp(car.speed / 8.0f, -1.0f, 1.0f);
            if (std::fabs(car.speed) > 0.15f) {
                car.yaw = WrapAngle(car.yaw + car.steerAngle * 2.1f * turnFactor * dt);
            }

            Vector3 forward = { -std::sin(car.yaw), 0.0f, -std::cos(car.yaw) };
            car.pos.x += forward.x * car.speed * dt;
            car.pos.z += forward.z * car.speed * dt;

            ResolveTreeCollisions(car.pos, 1.35f, forest, &car.speed);

            if (cockpitView) {
                camera.position = {
                    car.pos.x + forward.x * 0.15f,
                    car.pos.y + 1.42f,
                    car.pos.z + forward.z * 0.15f
                };
                camera.target = {
                    camera.position.x + forward.x * 10.0f,
                    camera.position.y - 0.15f,
                    camera.position.z + forward.z * 10.0f
                };
                camera.fovy = car.turboActive ? 68.0f : 58.0f;
            } else {
                camera.position = {
                    car.pos.x - forward.x * 7.5f,
                    car.pos.y + 3.6f,
                    car.pos.z - forward.z * 7.5f
                };
                camera.target = {
                    car.pos.x + forward.x * 4.0f,
                    car.pos.y + 1.1f,
                    car.pos.z + forward.z * 4.0f
                };
                camera.fovy = 55.0f;
            }
        } else {
            // Player walking on foot in the forest
            if (IsKeyDown(KEY_A)) player.yaw += 2.6f * dt;
            if (IsKeyDown(KEY_D)) player.yaw -= 2.6f * dt;
            player.yaw = WrapAngle(player.yaw);

            float moveDir = 0.0f;
            if (IsKeyDown(KEY_W)) moveDir += 1.0f;
            if (IsKeyDown(KEY_S)) moveDir -= 1.0f;

            Vector3 forward = { -std::sin(player.yaw), 0.0f, -std::cos(player.yaw) };
            player.pos.x += forward.x * moveDir * player.speed * dt;
            player.pos.z += forward.z * moveDir * player.speed * dt;

            ResolveTreeCollisions(player.pos, 0.5f, forest, nullptr);

            camera.position = {
                player.pos.x - forward.x * 4.5f,
                player.pos.y + 2.2f,
                player.pos.z - forward.z * 4.5f
            };
            camera.target = {
                player.pos.x + forward.x * 5.0f,
                player.pos.y + 1.2f,
                player.pos.z + forward.z * 5.0f
            };
            camera.fovy = 58.0f;
        }

        // Render 1980s low-res frame
        BeginTextureMode(retroTarget);
        ClearBackground(Color{ 125, 178, 212, 255 }); // Retro sky blue

        BeginMode3D(camera);

        // Forest ground plane + grid lines for 1980s depth cue
        DrawPlane(Vector3{ 0.0f, 0.0f, 0.0f }, Vector2{ WORLD_HALF_SIZE * 2.0f, WORLD_HALF_SIZE * 2.0f },
                  Color{ 36, 88, 40, 255 });
        DrawGrid(70, 4.0f);

        for (const auto& t : forest) {
            DrawTree1980(t);
        }

        // Draw car if outside or in chase view
        if (!car.driverInside || !cockpitView) {
            DrawCarExterior1980(car);
        }

        // Draw on-foot driver marker
        if (!car.driverInside) {
            DrawCylinder(Vector3{ player.pos.x, 0.0f, player.pos.z }, 0.35f, 0.35f, 1.5f, 8, Color{ 245, 210, 65, 255 });
            DrawSphere(Vector3{ player.pos.x, 1.7f, player.pos.z }, 0.28f, Color{ 245, 210, 65, 255 });
        }

        EndMode3D();

        if (car.driverInside && cockpitView) {
            DrawSteeringWheelHUD(car.steerAngle, car.turboActive);
        }

        // 1980s HUD
        int speedKmh = static_cast<int>(std::fabs(car.speed) * 4.5f);
        DrawRectangle(6, 6, 132, 34, Color{ 16, 20, 28, 210 });
        DrawText(TextFormat("SPD %03d KM/H", speedKmh), 12, 10, 10, RAYWHITE);
        DrawText(TextFormat("TURBO %03d%%", static_cast<int>(car.turboFuel)), 12, 24, 10,
                 car.turboActive ? ORANGE : SKYBLUE);

        if (!car.driverInside) {
            float dist = std::hypot(player.pos.x - car.pos.x, player.pos.z - car.pos.z);
            const char* msg = (dist < 3.6f) ? "PRESS [E] ENTER CAR" : "ON FOOT - WALK TO CAR";
            DrawText(msg, 12, RETRO_H - 18, 10, YELLOW);
        } else {
            DrawText("WASD:DRIVE  SHIFT:TURBO  E:EXIT  V:CAM", 12, RETRO_H - 12, 8, LIGHTGRAY);
        }

        EndTextureMode();

        // Upscale retro buffer to window
        BeginDrawing();
        ClearBackground(BLACK);
        Rectangle src = { 0.0f, static_cast<float>(RETRO_H), static_cast<float>(RETRO_W), -static_cast<float>(RETRO_H) };
        Rectangle dst = { 0.0f, 0.0f, static_cast<float>(WIN_W), static_cast<float>(WIN_H) };
        DrawTexturePro(retroTarget.texture, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
        EndDrawing();
    }

    UnloadRenderTexture(retroTarget);
    CloseWindow();
    return 0;
}
