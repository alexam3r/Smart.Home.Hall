#include "core/RtcState.h"

#include "Config.h"

namespace rtc_state {
namespace {

constexpr uint8_t kBitLightMotion = 1u << 0;
constexpr uint8_t kBitFloorMotion = 1u << 1;
constexpr uint8_t kBitWatchdogReboot = 1u << 2;

constexpr int16_t kMinTargetTenths = static_cast<int16_t>(cfg::FLOOR_MIN_TARGET_C * 10.0f + 0.5f);
constexpr int16_t kMaxTargetTenths = static_cast<int16_t>(cfg::FLOOR_MAX_TARGET_C * 10.0f + 0.5f);

}  // namespace

uint32_t computeCrc32(const uint8_t* data, size_t length) {
    uint32_t crc = 0xFFFFFFFFu;
    if (data != nullptr) {
        for (size_t i = 0; i < length; ++i) {
            crc ^= static_cast<uint32_t>(data[i]);
            for (int bit = 0; bit < 8; ++bit) {
                if ((crc & 1u) != 0u) {
                    crc = (crc >> 1) ^ 0xEDB88320u;
                } else {
                    crc >>= 1;
                }
            }
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

Packet pack(const Settings& settings, bool watchdogReboot) {
    Packet pkt{};
    pkt.magic = kMagic;
    pkt.targetTempTenths = settings.targetTempTenths;

    uint8_t flags = 0u;
    if (settings.lightMotionMode) {
        flags = static_cast<uint8_t>(flags | kBitLightMotion);
    }
    if (settings.floorMotionMode) {
        flags = static_cast<uint8_t>(flags | kBitFloorMotion);
    }
    if (watchdogReboot) {
        flags = static_cast<uint8_t>(flags | kBitWatchdogReboot);
    }
    pkt.flags = flags;
    pkt.reserved = 0u;
    pkt.crc32 = computeCrc32(reinterpret_cast<const uint8_t*>(&pkt), offsetof(Packet, crc32));
    return pkt;
}

bool unpack(const Packet& pkt, Settings& out, bool& watchdogReboot) {
    if (pkt.magic != kMagic) {
        return false;
    }

    const uint32_t expectedCrc =
        computeCrc32(reinterpret_cast<const uint8_t*>(&pkt), offsetof(Packet, crc32));
    if (pkt.crc32 != expectedCrc) {
        return false;
    }

    if (pkt.targetTempTenths < kMinTargetTenths || pkt.targetTempTenths > kMaxTargetTenths) {
        return false;
    }

    out.targetTempTenths = pkt.targetTempTenths;
    out.lightMotionMode = (pkt.flags & kBitLightMotion) != 0u;
    out.floorMotionMode = (pkt.flags & kBitFloorMotion) != 0u;
    watchdogReboot = (pkt.flags & kBitWatchdogReboot) != 0u;
    return true;
}

}  // namespace rtc_state
