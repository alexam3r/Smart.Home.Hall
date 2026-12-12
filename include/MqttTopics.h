#pragma once

namespace mqtt {

// Команды (контроллер подписан, retain не используется).
inline constexpr char LIGHT_CMD[] = "home/hall/light/light";
inline constexpr char LIGHT_BRIGHTNESS_CMD[] = "home/hall/light/brightness";
inline constexpr char LIGHT_MOTION_CMD[] = "home/hall/light/moveDetection";
inline constexpr char FLOOR_CMD[] = "home/hall/floor/floor";
inline constexpr char FLOOR_MOTION_CMD[] = "home/hall/floor/moveDetection";
inline constexpr char FLOOR_TARGET_CMD[] = "home/hall/floor/targetTemp";

// Состояния.
inline constexpr char LIGHT_STATE[] = "home/hall/light/light_state";
inline constexpr char LIGHT_BRIGHTNESS_STATE[] = "home/hall/light/brightness_state";
inline constexpr char LIGHT_MOTION_STATE[] = "home/hall/light/moveDetection_state";
inline constexpr char LIGHT_MOVE[] = "home/hall/light/move";
inline constexpr char FLOOR_STATE[] = "home/hall/floor/floor_state";
inline constexpr char FLOOR_HEAT_STATE[] = "home/hall/floor/floor_heat_state";
inline constexpr char FLOOR_MOTION_STATE[] = "home/hall/floor/moveDetection_state";
inline constexpr char FLOOR_TARGET_STATE[] = "home/hall/floor/targetTemp_state";

// Доступность (LWT), телеметрия и диагностика.
inline constexpr char AVAILABILITY[] = "home/hall/availability";
inline constexpr char TELEMETRY_STATE[] = "home/hall/state";
inline constexpr char DIAG_STATE[] = "home/hall/diag";

}  // namespace mqtt
