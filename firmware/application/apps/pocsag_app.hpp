/*
 * Copyright (C) 2015 Jared Boone, ShareBrained Technology, Inc.
 * Copyright (C) 2016 Furrtek
 *
 * This file is part of PortaPack.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; see the file COPYING.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street,
 * Boston, MA 02110-1301, USA.
 */

#ifndef __POCSAG_APP_H__
#define __POCSAG_APP_H__

#include "ui_widget.hpp"
#include "ui_freq_field.hpp"
#include "ui_receiver.hpp"
#include "ui_rssi.hpp"

#include "app_settings.hpp"
#include "log_file.hpp"
#include "pocsag.hpp"
#include "pocsag_packet.hpp"
#include "radio_state.hpp"

#include <array>
#include <functional>
#include <string>

class POCSAGLogger {
   public:
    Optional<File::Error> append(const std::filesystem::path& filename) {
        return log_file.append(filename);
    }

    void log_raw_data(const pocsag::POCSAGPacket& packet, const uint32_t frequency);
    void log_decoded(Timestamp timestamp, const std::string& text);

   private:
    LogFile log_file{};
};

namespace ui {

class BaudIndicator : public Widget {
   public:
    BaudIndicator(Point position)
        : Widget{{position, {5, height}}} {}

    void paint(Painter& painter) override;
    void set_rate(uint16_t rate) {
        if (rate != rate_) {
            rate_ = rate;
            set_dirty();
        }
    }

   private:
    static constexpr uint8_t height = 16;
    uint16_t rate_ = 0;
};

class BitsIndicator : public Widget {
   public:
    BitsIndicator(Point position)
        : Widget{{position, {2, height}}} {}

    void paint(Painter& painter) override;
    void set_bits(uint32_t bits) {
        if (bits != bits_) {
            bits_ = bits;
            set_dirty();
        }
    }

   private:
    static constexpr uint8_t height = 16;
    uint32_t bits_ = 0;
};

class FrameIndicator : public Widget {
   public:
    FrameIndicator(Point position)
        : Widget{{position, {4, height}}} {}

    void paint(Painter& painter) override;
    void set_frames(uint8_t frame_count) {
        if (frame_count != frame_count_) {
            frame_count_ = frame_count;
            set_dirty();
        }
    }

    void set_sync(bool has_sync) {
        if (has_sync != has_sync_) {
            has_sync_ = has_sync;
            set_dirty();
        }
    }

   private:
    static constexpr uint8_t height = 16;
    uint8_t frame_count_ = 0;
    bool has_sync_ = false;
};

/* Console that keeps the recent text and draws it again when the
 * view is shown again (e.g. after the Config screen). The base
 * Console only redraws the last text written. */
class HistoryConsole : public Console {
   public:
    using Console::Console;

    void write(const std::string& message);
    void writeln(const std::string& message) { write(message + "\n"); }
    void clear(bool clear_buffer);
    void paint(Painter&) override;

   private:
    /* About a screen and a half of text. */
    static constexpr size_t history_max = 1536;
    std::string history_{};
};

enum POCSAGFilter : uint8_t {
    FILTER_NONE,
    FILTER_DROP,
    FILTER_KEEP
};

struct POCSAGSettings {
    bool enable_small_font = false;
    bool enable_logging = false;
    bool enable_raw_log = false;
    bool hide_bad_data = false;
    bool hide_addr_only = false;
    bool enable_numeric_detect = true; /* heuristic alpha/numeric type detection */
    uint8_t filter_mode = false;
    int32_t baud_rate = -1;
    uint32_t filter_address = 0;
    bool time_seconds = true; /* HH:MM:SS instead of HH:MM */
    uint8_t dup_seconds = 0;  /* duplicate filter window in seconds, 0 = off */
};

class POCSAGSettingsView : public View {
   public:
    POCSAGSettingsView(NavigationView& nav, POCSAGSettings& settings);

    std::string title() const override { return "POCSAG Config"; };
    void focus() override { button_save.focus(); }

   private:
    POCSAGSettings& settings_;

    OptionsField opt_baud_rate{
        {8 * 8, 0 * 16},
        4,
        {{"Auto", -1},
         {" 512", 0},
         {"1200", 1},
         {"2400", 2}}};

    /* Duplicate filter: hide the same address + text seen within N seconds
     * (pagers often send a page 2-3 times in a row). */
    OptionsField opt_dup_seconds{
        {20 * 8, 0 * 16},
        3,
        {{"Off", 0},
         {" 3s", 3},
         {" 5s", 5},
         {"10s", 10},
         {"30s", 30},
         {" 1m", 60}}};

    Labels labels{
        {{2 * 8, 0 * 16}, "Baud:", Theme::getInstance()->fg_light->foreground},
        {{15 * 8, 0 * 16}, "Dups:", Theme::getInstance()->fg_light->foreground},
        {{2 * 8, 14 * 16}, "Filter Mode:", Theme::getInstance()->fg_light->foreground},
        {{2 * 8, 15 * 16}, "Filter Addr:", Theme::getInstance()->fg_light->foreground},
    };

    /* Checkboxes: 24 px apart, starting at row 2. */
    Checkbox check_log{
        {2 * 8, 2 * 16 + 0 * 24},
        10,
        "Enable Log"};

    Checkbox check_log_raw{
        {2 * 8, 2 * 16 + 1 * 24},
        12,
        "Log Raw Data"};

    Checkbox check_small_font{
        {2 * 8, 2 * 16 + 2 * 24},
        4,
        "Use Small Font"};

    Checkbox check_hide_bad{
        {2 * 8, 2 * 16 + 3 * 24},
        22,
        "Hide Bad Data"};

    Checkbox check_hide_addr_only{
        {2 * 8, 2 * 16 + 4 * 24},
        22,
        "Hide Addr Only"};

    Checkbox check_numeric_detect{
        {2 * 8, 2 * 16 + 5 * 24},
        22,
        "Detect Numeric"};

    Checkbox check_time_seconds{
        {2 * 8, 2 * 16 + 6 * 24},
        22,
        "Time With Seconds"};

    OptionsField opt_filter_mode{
        {15 * 8, 14 * 16},
        4,
        {{"None", FILTER_NONE},
         {"Drop", FILTER_DROP},
         {"Keep", FILTER_KEEP}}};

    SymField field_filter_address{
        {15 * 8, 15 * 16},
        7,
        SymField::Type::Dec,
        true /*explicit_edit*/};

    Button button_save{
        {UI_POS_X_CENTER(10), UI_POS_Y(17), 10 * 8, 2 * 16},
        "Save"};
};

class POCSAGAppView : public View {
   public:
    POCSAGAppView(NavigationView& nav);
    ~POCSAGAppView();

    std::string title() const override { return "POCSAG RX"; };
    void focus() override;

   private:
    bool logging() const { return settings_.enable_logging; };
    bool logging_raw() const { return settings_.enable_raw_log; };
    bool hide_bad_data() const { return settings_.hide_bad_data; };
    bool hide_addr_only() const { return settings_.hide_addr_only; };

    NavigationView& nav_;
    RxRadioState radio_state_{
        466175000 /* frequency*/,
        max283x::filter::bandwidth_minimum /* bandwidth */,
        3072000 /* sampling rate */
    };

    // Settings
    POCSAGSettings settings_{};
    app_settings::SettingsManager app_settings_{
        "rx_pocsag"sv,
        app_settings::Mode::RX,
        {
            {"small_font"sv, &settings_.enable_small_font},
            {"enable_logging"sv, &settings_.enable_logging},
            {"enable_raw_log"sv, &settings_.enable_raw_log},
            {"filter_mode"sv, &settings_.filter_mode},
            {"filter_address"sv, &settings_.filter_address},
            {"hide_bad_data"sv, &settings_.hide_bad_data},
            {"hide_addr_only"sv, &settings_.hide_addr_only},
            {"numeric_detect"sv, &settings_.enable_numeric_detect},
            {"baud_rate"sv, &settings_.baud_rate},
            {"time_seconds"sv, &settings_.time_seconds},
            {"dup_seconds"sv, &settings_.dup_seconds},
        }};

    void refresh_ui();
    bool ignore_address(uint32_t address) const;
    void handle_decoded(Timestamp timestamp, const std::string& prefix);
    void on_packet(const POCSAGPacketMessage* message);
    void on_stats(const POCSAGStatsMessage* stats);

    /* Counters shown under the top bar; reset by "Clear".
     * Msg/Tone: each new page once (also bad ones), not repeats.
     * Dup: repeats hidden by the duplicate filter.
     * Bad: pages with >= 3 bit errors; part of Msg/Tone.
     * (The number at the top left counts batches, not pages.) */
    uint16_t msg_count_ = 0;
    uint16_t tone_count_ = 0;
    uint16_t dup_count_ = 0;
    uint16_t bad_count_ = 0;
    void update_counters();

    /* Duplicate filter. Recent pages: address, function, text, time seen. */
    struct RecentPage {
        uint32_t address = 0;
        uint32_t function = 0;
        systime_t time = 0;
        bool used = false;
        std::string text{};
    };
    static constexpr size_t recent_size = 8;
    static constexpr size_t recent_text_max = 120; /* chars compared */
    std::array<RecentPage, recent_size> recent_{};
    size_t recent_next_ = 0;

    /* Finds a recent page with this address/function whose text equals
     * (exact) or starts with (!exact) 'text', seen within the window
     * before time 'at'. nullptr if none. */
    RecentPage* find_recent(uint32_t address, uint32_t function, const std::string& text, bool exact, systime_t at);
    void remember(uint32_t address, uint32_t function, const std::string& text);

    /* The message being received. While it matches a recent page
     * ('holding_'), its console text is held back in 'held_'. */
    bool in_message_ = false;
    bool holding_ = false;
    bool cur_bad_ = false; /* first part had >= 3 bit errors */
    systime_t message_time_ = 0;  /* last part received */
    systime_t message_start_ = 0; /* first part received; the window is checked from here */
    uint32_t cur_address_ = 0;
    uint32_t cur_function_ = 0;
    std::string cur_text_{};
    std::string held_{};
    void show(const std::string& text);
    void finish_message();

    uint32_t last_address = 0;
    uint16_t current_bitrate = 0;    /* bitrate of current packet being decoded */
    bool current_inverted = false;   /* polarity of current packet being decoded */
    uint8_t serial_numeric_sent = 0; /* numeric chars already sent to serial/GUI */

    pocsag::EccContainer ecc{};
    pocsag::POCSAGState pocsag_state{&ecc};
    POCSAGLogger logger{};
    uint16_t packet_count = 0;

    RxFrequencyField field_frequency{
        {UI_POS_X(0), 0 * 8},
        nav_};

    RFAmpField field_rf_amp{
        {11 * 8, UI_POS_Y(0)}};
    LNAGainField field_lna{
        {13 * 8, UI_POS_Y(0)}};
    VGAGainField field_vga{
        {16 * 8, UI_POS_Y(0)}};

    RSSI rssi{
        {19 * 8 - 4, 3, UI_POS_WIDTH_REMAINING(26), 4}};
    Audio audio{
        {19 * 8 - 4, 8, UI_POS_WIDTH_REMAINING(26), 4}};

    NumberField field_squelch{
        {UI_POS_X_RIGHT(6), UI_POS_Y(0)},
        2,
        {0, 99},
        1,
        ' ',
        true /*wrap*/};
    AudioVolumeField field_volume{
        {UI_POS_X_RIGHT(2), UI_POS_Y(0)}};

    Image image_status{
        {0 * 8 + 4, 1 * 16 + 2, 16, 16},
        &bitmap_icon_pocsag,
        Theme::getInstance()->bg_darkest->foreground,
        Theme::getInstance()->bg_darkest->background};

    Text text_packet_count{
        {3 * 8, 1 * 16 + 2, 5 * 8, 16},
        "0"};

    BitsIndicator widget_bits{
        {8 * 8 + 1, 1 * 16 + 2}};

    FrameIndicator widget_frames{
        {8 * 8 + 4, 1 * 16 + 2}};

    BaudIndicator widget_baud{
        {8 * 9 + 1, 1 * 16 + 2}};

    Button button_filter_last{
        {10 * 8, 1 * 16, 12 * 8, 20},
        "Filter Last"};

    Button button_config{
        {22 * 8, 1 * 16, 8 * 8, 20},
        "Config"};

    Text text_counters{
        {0 * 8, 2 * 16 + 6, 22 * 8, 16},
        ""};

    Button button_clear{
        {22 * 8, 2 * 16 + 2, 8 * 8, 20},
        "Clear"};

    // 74 == status bar (16) + top controls (3 * 16 + 10).
    HistoryConsole console{
        {0, 3 * 16 + 10, screen_width, screen_height - 74}};

    void on_freqchg(int64_t freq);

    MessageHandlerRegistration message_handler_freqchg{
        Message::ID::FreqChangeCommand,
        [this](Message* const p) {
            const auto message = static_cast<const FreqChangeCommandMessage*>(p);
            this->on_freqchg(message->freq);
        }};

    MessageHandlerRegistration message_handler_packet{
        Message::ID::POCSAGPacket,
        [this](Message* const p) {
            const auto message = static_cast<const POCSAGPacketMessage*>(p);
            this->on_packet(message);
        }};

    MessageHandlerRegistration message_handler_stats{
        Message::ID::POCSAGStats,
        [this](Message* const p) {
            const auto stats = static_cast<const POCSAGStatsMessage*>(p);
            this->on_stats(stats);
        }};
};

} /* namespace ui */

#endif /*__POCSAG_APP_H__*/
