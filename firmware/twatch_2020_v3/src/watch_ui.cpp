/**
 * @file watch_ui.cpp
 * @brief Implementation of the 240x240 high-contrast TFT status dashboard for T-Watch-2020 V3.
 */

#include "watch_ui.h"

#include <Arduino.h>
#include <stdio.h>

namespace haptic {

namespace {
constexpr uint16_t kColBg = 0x0842;      // Deep navy
constexpr uint16_t kColCard = 0x18E5;    // Slate card
constexpr uint16_t kColAccent = 0x3DFD;  // Sky cyan
constexpr uint16_t kColText = TFT_WHITE;
constexpr uint16_t kColMuted = 0x94B2;
}  // namespace

uint16_t WatchUi::zoneColor(ProximityZone zone) {
    switch (zone) {
        case ProximityZone::kCritical: return TFT_RED;
        case ProximityZone::kNear:     return TFT_ORANGE;
        case ProximityZone::kMedium:   return TFT_YELLOW;
        case ProximityZone::kFar:      return kColAccent;
        case ProximityZone::kClear:
        default:                       return TFT_GREEN;
    }
}

void WatchUi::begin(TTGOClass* watch) {
    watch_ = watch;
    if (!watch_ || !watch_->tft) {
        return;
    }
    watch_->openBL();
    watch_->bl->adjust(twatch_config::kDisplayBrightness);

    TFT_eSPI* tft = watch_->tft;
    tft->fillScreen(kColBg);
    tft->setTextColor(kColAccent, kColBg);
    tft->setTextDatum(TL_DATUM);
    tft->drawString("HAPTIC", 12, 10, 4);
    dirty_ = true;
}

void WatchUi::onAlert(const WatchAlertPacket& pkt, uint32_t now_ms) {
    last_pkt_ = pkt;
    has_packet_ = true;
    last_rx_ms_ = now_ms;
    dirty_ = true;
}

void WatchUi::setFallAlarmLatched(bool latched) {
    if (fall_latched_ != latched) {
        fall_latched_ = latched;
        dirty_ = true;
    }
}

void WatchUi::tick(uint32_t now_ms) {
    if (!watch_ || !watch_->tft) {
        return;
    }
    if (!dirty_ && (now_ms - last_draw_ms_) < twatch_config::kUiRefreshIntervalMs) {
        return;
    }
    dirty_ = false;
    last_draw_ms_ = now_ms;

    TFT_eSPI* tft = watch_->tft;
    const bool linked = has_packet_ && ((now_ms - last_rx_ms_) < twatch_config::kLinkTimeoutMs);
    int batt = watch_->power ? watch_->power->getBattPercentage() : 0;
    if (batt < 0) batt = 0;
    if (batt > 100) batt = 100;
    const bool charging = watch_->power ? watch_->power->isChargeing() : false;
    const bool low_batt = (!charging && batt <= twatch_config::kLowBatteryThresholdPct);

    // Top-right: link dot + battery percentage + graphical battery bar
    tft->fillRect(108, 6, 128, 32, kColBg);

    // Link status dot + label
    tft->fillCircle(116, 21, 4, linked ? TFT_GREEN : TFT_RED);
    tft->setTextDatum(TL_DATUM);
    tft->setTextColor(linked ? TFT_GREEN : TFT_RED, kColBg);
    tft->drawString(linked ? "LN" : "--", 124, 13, 2);

    // Battery percentage text
    const uint16_t batt_col = charging      ? kColAccent
                              : (batt <= 20) ? TFT_RED
                              : (batt <= 50) ? TFT_YELLOW
                                             : TFT_GREEN;
    tft->setTextDatum(TR_DATUM);
    tft->setTextColor(batt_col, kColBg);
    char pct_str[10];
    snprintf(pct_str, sizeof(pct_str), "%d%%", batt);
    tft->drawString(pct_str, 188, 13, 2);

    // Graphical battery body (x=192..228, y=13..29) + terminal nub
    constexpr int kBx = 192;
    constexpr int kBy = 13;
    constexpr int kBw = 36;
    constexpr int kBh = 16;
    tft->drawRoundRect(kBx, kBy, kBw, kBh, 3, TFT_WHITE);
    tft->fillRect(kBx + kBw, kBy + 4, 3, kBh - 8, TFT_WHITE);
    const int fill_w = ((kBw - 4) * batt) / 100;
    if (fill_w > 0) {
        tft->fillRect(kBx + 2, kBy + 2, fill_w, kBh - 4, batt_col);
    }

    // Emergency Fall Banner OR Normal Object/Zone Banner
    const bool emergency = fall_latched_ ||
                           (linked && (last_pkt_.fall_state == FallState::kFallConfirmed ||
                                       last_pkt_.type == AlertType::kFallEmergency));
    const uint16_t banner_col = emergency ? TFT_RED : kColCard;
    tft->fillRoundRect(10, 44, 220, 62, 8, banner_col);
    tft->setTextDatum(MC_DATUM);

    if (emergency) {
        tft->setTextColor(TFT_WHITE, TFT_RED);
        tft->drawString("FALL DETECTED!", 120, 66, 4);
        tft->drawString("PRESS BTN TO STOP", 120, 92, 2);
    } else if (!linked) {
        tft->setTextColor(kColMuted, kColCard);
        tft->drawString("Waiting for Headset...", 120, 75, 2);
    } else if (last_pkt_.object != ObjectClass::kUnknown && last_pkt_.confidence_pct > 0) {
        tft->setTextColor(kColAccent, kColCard);
        char obj_line[32];
        snprintf(obj_line, sizeof(obj_line), "%s (%s)",
                 objectClassToString(last_pkt_.object),
                 directionToString(last_pkt_.direction));
        tft->drawString(obj_line, 120, 68, 4);
        tft->setTextColor(kColMuted, kColCard);
        char conf_line[24];
        snprintf(conf_line, sizeof(conf_line), "Confidence %u%%", last_pkt_.confidence_pct);
        tft->drawString(conf_line, 120, 94, 2);
    } else {
        const uint16_t zc = zoneColor(last_pkt_.proximity_zone);
        tft->setTextColor(zc, kColCard);
        char prox_line[32];
        snprintf(prox_line, sizeof(prox_line), "Zone %u (%s)",
                 static_cast<unsigned>(last_pkt_.proximity_zone),
                 directionToString(last_pkt_.direction));
        tft->drawString(prox_line, 120, 75, 4);
    }

    // 3x ToF Distance Cards (Left, Center, Right)
    static constexpr const char* kLabels[kTofSensorCount] = {"LEFT", "CTR", "RIGHT"};
    for (uint8_t i = 0; i < kTofSensorCount; ++i) {
        const int x = 10 + i * 75;
        tft->fillRoundRect(x, 118, 70, 76, 6, kColCard);
        tft->setTextDatum(TC_DATUM);
        tft->setTextColor(kColMuted, kColCard);
        tft->drawString(kLabels[i], x + 35, 126, 2);

        const uint16_t d = linked ? last_pkt_.distances_mm[i] : kDistanceInvalidMm;
        char d_str[12];
        if (d == kDistanceInvalidMm) {
            snprintf(d_str, sizeof(d_str), "---");
            tft->setTextColor(kColMuted, kColCard);
        } else {
            snprintf(d_str, sizeof(d_str), "%u", d);
            const uint16_t col = (d <= 400)    ? TFT_RED
                                 : (d <= 800)  ? TFT_ORANGE
                                 : (d <= 1400) ? TFT_YELLOW
                                               : TFT_GREEN;
            tft->setTextColor(col, kColCard);
        }
        tft->drawString(d_str, x + 35, 152, 2);
        tft->setTextColor(kColMuted, kColCard);
        tft->drawString("mm", x + 35, 174, 1);
    }

    // Footer status line (or LOW BATTERY alert banner)
    tft->fillRect(10, 204, 220, 28, low_batt ? TFT_RED : kColBg);
    tft->setTextDatum(MC_DATUM);
    if (low_batt) {
        tft->setTextColor(TFT_WHITE, TFT_RED);
        tft->drawString("LOW BATTERY - CHARGE!", 120, 218, 2);
    } else {
        tft->setTextColor(kColMuted, kColBg);
        char foot[32];
        snprintf(foot, sizeof(foot), "ESP-NOW Seq #%u", linked ? last_pkt_.sequence_num : 0U);
        tft->drawString(foot, 120, 218, 2);
    }
}

}  // namespace haptic
