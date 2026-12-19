/**
 * @file watch_ui.h
 * @brief Minimalist high-contrast 240x240 TFT status dashboard for LILYGO T-Watch-2020 V3.
 */

#ifndef HAPTIC_TWATCH_UI_H
#define HAPTIC_TWATCH_UI_H

#include <stdint.h>

#include "config.h"
#include "haptic_protocol.h"

namespace haptic {

/**
 * @brief Renders live link status, battery %, ToF distances, object announcements,
 *        and fall emergency banners on the T-Watch 240x240 display.
 */
class WatchUi {
public:
    /**
     * @brief Turns on backlight and renders the initial Haptic boot/status layout.
     * @param watch Pointer to initialized TTGOClass singleton.
     */
    void begin(TTGOClass* watch);

    /**
     * @brief Updates the cached alert state from a newly received ESP-NOW packet.
     * @param pkt Latest WatchAlertPacket.
     * @param now_ms Current millis() timestamp.
     */
    void onAlert(const WatchAlertPacket& pkt, uint32_t now_ms);

    /**
     * @brief Latches or clears the red Fall Emergency banner until the user presses the side button.
     * @param latched true while fall alarm is actively ringing.
     */
    void setFallAlarmLatched(bool latched);

    /**
     * @brief Periodically refreshes dynamic fields (link state, battery, distances, alerts).
     * @param now_ms Current millis() timestamp.
     */
    void tick(uint32_t now_ms);

private:
    static uint16_t zoneColor(ProximityZone zone);

    TTGOClass* watch_ = nullptr;
    WatchAlertPacket last_pkt_{};
    bool has_packet_ = false;
    bool fall_latched_ = false;
    bool dirty_ = true;
    uint32_t last_rx_ms_ = 0;
    uint32_t last_draw_ms_ = 0;
};

}  // namespace haptic

#endif  // HAPTIC_TWATCH_UI_H
