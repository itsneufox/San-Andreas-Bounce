#define GTASA
#define PLUGIN_SGV_10US
#define _X86_
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdlib>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "rw/rwcore.h"
#include "rw/rpworld.h"
#include "safetyhook.hpp"

namespace {

struct Config {
    float bpm = 120.0f;
    float amplitude = 0.33f;
    int easing = 0;
    bool enabled = true;
    bool synchronized = true;
    bool logging = false;
};

using CVehicle = void;
using EntityRenderFn = void(__thiscall*)(CVehicle*);
using AtomicRenderFn = RpAtomic*(__cdecl*)(RpAtomic*);

struct VehicleBounceState {
    RwMatrix anchor{};
    float value{};
};

Config g_config;
std::unordered_set<RpClump*> g_vehicleClumps;
std::unordered_map<RpClump*, VehicleBounceState> g_vehicleBounceStates;
std::unordered_map<RpClump*, float> g_vehiclePhaseOffsets;
HMODULE g_module{};
std::unique_ptr<safetyhook::InlineHook> g_renderHook;
std::unique_ptr<safetyhook::InlineHook> g_atomicRenderHook;
LARGE_INTEGER g_frequency{};
LARGE_INTEGER g_start{};

constexpr uintptr_t kEntityRender = 0x534310;
constexpr uintptr_t kRwFrameUpdateObjects = 0x7F0910;
constexpr uintptr_t kRwFrameGetLtm = 0x7F0990;
constexpr uintptr_t kAtomicDefaultRender = 0x7491C0;

uintptr_t GameAddress(uintptr_t address);
void Log(const char* format, ...);

struct EntityPrefix {
    unsigned char unused[0x14];
    RwMatrix* matrix;
    RpClump* rwClump;
};

void UpdateVehicleRwFrame(CVehicle* vehicle) {
    auto* layout = reinterpret_cast<EntityPrefix*>(vehicle);
    if (!layout->rwClump)
        return;

    auto* root = RpClumpGetFrame(layout->rwClump);
    if (!root)
        return;

    using UpdateObjectsFn = RwFrame*(__cdecl*)(RwFrame*);
    reinterpret_cast<UpdateObjectsFn>(GameAddress(kRwFrameUpdateObjects))(root);
}

RwMatrix* FrameLtm(RwFrame* frame);

RwMatrix* FrameLtm(RwFrame* frame) {
    using GetLtmFn = RwMatrix*(__cdecl*)(RwFrame*);
    return reinterpret_cast<GetLtmFn>(GameAddress(kRwFrameGetLtm))(frame);
}

std::string ConfigPath() {
    char modulePath[MAX_PATH]{};
    GetModuleFileNameA(g_module, modulePath, MAX_PATH);
    std::string path(modulePath);
    const auto slash = path.find_last_of("\\/");
    return path.substr(0, slash == std::string::npos ? 0 : slash + 1) + "SAbounce.ini";
}

void Log(const char* format, ...) {
    if (!g_config.logging)
        return;

    char modulePath[MAX_PATH]{};
    GetModuleFileNameA(g_module, modulePath, MAX_PATH);
    std::string path(modulePath);
    const auto slash = path.find_last_of("\\/");
    path = path.substr(0, slash == std::string::npos ? 0 : slash + 1) + "SAbounce.log";

    char message[512]{};
    va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    HANDLE file = CreateFileA(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;

    DWORD written{};
    WriteFile(file, message, static_cast<DWORD>(std::strlen(message)), &written, nullptr);
    WriteFile(file, "\r\n", 2, &written, nullptr);
    CloseHandle(file);
}

float ReadFloat(const char* section, const char* key, float fallback, const std::string& path) {
    char value[64]{};
    const auto fallbackText = std::to_string(fallback);
    GetPrivateProfileStringA(section, key, fallbackText.c_str(), value, sizeof(value), path.c_str());
    char* end = nullptr;
    const float result = std::strtof(value, &end);
    return end == value ? fallback : result;
}

void LoadConfig() {
    const auto path = ConfigPath();
    g_config.bpm = std::clamp(ReadFloat("Bounce", "BPM", g_config.bpm, path), 1.0f, 600.0f);
    g_config.amplitude = std::clamp(ReadFloat("Bounce", "Amplitude", g_config.amplitude, path), 0.0f, 2.0f);
    g_config.easing = std::clamp(static_cast<int>(GetPrivateProfileIntA("Bounce", "Easing", g_config.easing, path.c_str())), 0, 10);
    g_config.enabled = GetPrivateProfileIntA("Bounce", "Enabled", g_config.enabled ? 1 : 0, path.c_str()) != 0;
    g_config.synchronized = GetPrivateProfileIntA("Bounce", "Synchronized", g_config.synchronized ? 1 : 0, path.c_str()) != 0;
    g_config.logging = GetPrivateProfileIntA("Bounce", "Logging", g_config.logging ? 1 : 0, path.c_str()) != 0;
}

float Ease(float x, int type) {
    switch (type) {
    case 0: return x;
    case 1: return -(std::cosf(3.14159265f * x) - 1.0f) * 0.5f;
    case 2: return x < 0.5f ? 2.0f * x * x : 1.0f - std::powf(-2.0f * x + 2.0f, 2.0f) * 0.5f;
    case 3: return x < 0.5f ? 4.0f * x * x * x : 1.0f - std::powf(-2.0f * x + 2.0f, 3.0f) * 0.5f;
    case 10: {
        const auto easeOutBounce = [](float t) {
            constexpr float n1 = 7.5625f;
            constexpr float d1 = 2.75f;
            if (t < 1.0f / d1) return n1 * t * t;
            if (t < 2.0f / d1) { t -= 1.5f / d1; return n1 * t * t + 0.75f; }
            if (t < 2.5f / d1) { t -= 2.25f / d1; return n1 * t * t + 0.9375f; }
            t -= 2.625f / d1;
            return n1 * t * t + 0.984375f;
        };
        return x < 0.5f
            ? (1.0f - easeOutBounce(1.0f - 2.0f * x)) * 0.5f
            : (1.0f + easeOutBounce(2.0f * x - 1.0f)) * 0.5f;
    }
    default: return x;
    }
}

float BounceValue(float phaseOffset) {
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    const double seconds = static_cast<double>(now.QuadPart - g_start.QuadPart) /
                           static_cast<double>(g_frequency.QuadPart);
    float phase = std::fmod(static_cast<float>(seconds) * g_config.bpm / 60.0f + phaseOffset, 1.0f);
    if (phase < 0.0f)
        phase += 1.0f;
    const float pingPong = phase < 0.5f ? phase * 2.0f : (1.0f - phase) * 2.0f;
    return (Ease(pingPong, g_config.easing) - 0.5f) * 2.0f * g_config.amplitude;
}

float VehiclePhaseOffset(RpClump* clump) {
    const auto existing = g_vehiclePhaseOffsets.find(clump);
    if (existing != g_vehiclePhaseOffsets.end())
        return existing->second;

    auto key = static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(clump));
    key ^= key >> 17;
    key *= static_cast<std::uintptr_t>(0xed5ad4bbU);
    key ^= key >> 11;
    const float offset = static_cast<float>(key & 0xffffU) / 65536.0f;
    g_vehiclePhaseOffsets.emplace(clump, offset);
    return offset;
}

RwV3d ScalePointAroundAnchor(const RwV3d& point, const RwMatrix& anchor, float horizontal, float vertical) {
    const RwV3d delta{
        point.x - anchor.pos.x,
        point.y - anchor.pos.y,
        point.z - anchor.pos.z,
    };
    const float localX = delta.x * anchor.right.x + delta.y * anchor.right.y + delta.z * anchor.right.z;
    const float localY = delta.x * anchor.up.x + delta.y * anchor.up.y + delta.z * anchor.up.z;
    const float localZ = delta.x * anchor.at.x + delta.y * anchor.at.y + delta.z * anchor.at.z;
    return {
        anchor.pos.x + anchor.right.x * localX * horizontal + anchor.up.x * localY * horizontal + anchor.at.x * localZ * vertical,
        anchor.pos.y + anchor.right.y * localX * horizontal + anchor.up.y * localY * horizontal + anchor.at.y * localZ * vertical,
        anchor.pos.z + anchor.right.z * localX * horizontal + anchor.up.z * localY * horizontal + anchor.at.z * localZ * vertical,
    };
}

RwV3d ScaleVectorAroundAnchor(const RwV3d& vector, const RwMatrix& anchor, float horizontal, float vertical) {
    const float localX = vector.x * anchor.right.x + vector.y * anchor.right.y + vector.z * anchor.right.z;
    const float localY = vector.x * anchor.up.x + vector.y * anchor.up.y + vector.z * anchor.up.z;
    const float localZ = vector.x * anchor.at.x + vector.y * anchor.at.y + vector.z * anchor.at.z;
    return {
        anchor.right.x * localX * horizontal + anchor.up.x * localY * horizontal + anchor.at.x * localZ * vertical,
        anchor.right.y * localX * horizontal + anchor.up.y * localY * horizontal + anchor.at.y * localZ * vertical,
        anchor.right.z * localX * horizontal + anchor.up.z * localY * horizontal + anchor.at.z * localZ * vertical,
    };
}

void ApplySharedVehicleScale(RwMatrix& matrix, const RwMatrix& anchor, float horizontal, float vertical) {
    matrix.pos = ScalePointAroundAnchor(matrix.pos, anchor, horizontal, vertical);
    matrix.right = ScaleVectorAroundAnchor(matrix.right, anchor, horizontal, vertical);
    matrix.up = ScaleVectorAroundAnchor(matrix.up, anchor, horizontal, vertical);
    matrix.at = ScaleVectorAroundAnchor(matrix.at, anchor, horizontal, vertical);
}

void ApplyBounce(CVehicle* vehicle) {
    if (!vehicle || !g_config.enabled)
        return;

    const auto entityInfo = *reinterpret_cast<const unsigned char*>(reinterpret_cast<const unsigned char*>(vehicle) + 0x36);
    if ((entityInfo & 0x07) != 2)
        return;

    auto* layout = reinterpret_cast<EntityPrefix*>(vehicle);
    if (!layout->rwClump)
        return;

    UpdateVehicleRwFrame(vehicle);
    auto* root = RpClumpGetFrame(layout->rwClump);
    if (!root)
        return;

    auto* anchor = FrameLtm(root);
    if (!anchor)
        return;

    const float phaseOffset = g_config.synchronized ? 0.0f : VehiclePhaseOffset(layout->rwClump);
    const float value = BounceValue(phaseOffset);
    g_vehicleBounceStates[layout->rwClump] = {*anchor, value};
    g_vehicleClumps.insert(layout->rwClump);
}

uintptr_t GameAddress(uintptr_t address) {
    return reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) + address - 0x400000;
}

void __fastcall EntityRenderHook(CVehicle* vehicle, int) {
    ApplyBounce(vehicle);
    auto* original = g_renderHook ? g_renderHook->original<EntityRenderFn>() : nullptr;
    if (original)
        original(vehicle);
}

RpAtomic* __cdecl AtomicDefaultRenderHook(RpAtomic* atomic) {
    auto* original = g_atomicRenderHook ? g_atomicRenderHook->original<AtomicRenderFn>() : nullptr;
    if (!original || !atomic)
        return original ? original(atomic) : atomic;

    if (!g_config.enabled)
        return original(atomic);

    auto* clump = RpAtomicGetClump(atomic);
    if (!clump || g_vehicleClumps.find(clump) == g_vehicleClumps.end())
        return original(atomic);

    auto* frame = RpAtomicGetFrame(atomic);
    if (!frame)
        return original(atomic);

    auto* matrix = FrameLtm(frame);
    if (!matrix)
        return original(atomic);

    const auto stateIt = g_vehicleBounceStates.find(clump);
    if (stateIt == g_vehicleBounceStates.end())
        return original(atomic);

    const auto& state = stateIt->second;
    const float horizontal = 1.0f + state.value;
    const float vertical = 1.0f - state.value;
    const RwMatrix originalMatrix = *matrix;
    ApplySharedVehicleScale(*matrix, state.anchor, horizontal, vertical);
    const auto result = original(atomic);

    *matrix = originalMatrix;
    return result;
}

void Install() {
    LoadConfig();
    Log("install target=%p bpm=%.2f amplitude=%.2f enabled=%d", reinterpret_cast<void*>(GameAddress(kEntityRender)),
        g_config.bpm, g_config.amplitude, g_config.enabled ? 1 : 0);
    QueryPerformanceFrequency(&g_frequency);
    QueryPerformanceCounter(&g_start);
    auto hook = safetyhook::InlineHook::create(
        reinterpret_cast<void*>(GameAddress(kEntityRender)),
        reinterpret_cast<void*>(&EntityRenderHook));
    if (hook) {
        g_renderHook = std::make_unique<safetyhook::InlineHook>(std::move(*hook));
        Log("hook installed trampoline=%p", reinterpret_cast<void*>(g_renderHook->trampoline().address()));
    } else {
        Log("hook failed type=%u", static_cast<unsigned>(hook.error().type));
    }

    auto atomicHook = safetyhook::InlineHook::create(
        reinterpret_cast<void*>(GameAddress(kAtomicDefaultRender)),
        reinterpret_cast<void*>(&AtomicDefaultRenderHook));
    if (atomicHook) {
        g_atomicRenderHook = std::make_unique<safetyhook::InlineHook>(std::move(*atomicHook));
        Log("atomic hook installed trampoline=%p", reinterpret_cast<void*>(g_atomicRenderHook->trampoline().address()));
    } else {
        Log("atomic hook failed type=%u", static_cast<unsigned>(atomicHook.error().type));
    }
}

DWORD WINAPI InstallThread(LPVOID) {
    Sleep(1000);
    Install();
    return 0;
}

} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        g_module = module;
        Log("dll attached");
        CreateThread(nullptr, 0, InstallThread, nullptr, 0, nullptr);
    }
    return TRUE;
}
