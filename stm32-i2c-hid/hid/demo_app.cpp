/// @file
///
/// @author Benedek Kupper
/// @date   2024
///
/// @copyright
///         This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
///         If a copy of the MPL was not distributed with this file, You can obtain one at
///         https://mozilla.org/MPL/2.0/.
///
#include "hid/demo_app.hpp"

extern void set_led(bool on);

using namespace hid;

demo_app& demo_app::instance()
{
    static demo_app app;
    return app;
}

hid::session& demo_app::start(const hid::session::params& params)
{
    return session_.emplace(params);
}

void demo_app::stop([[maybe_unused]] hid::session& sess)
{
    session_.reset();
}

void demo_app::button_state_change(bool pressed)
{
    if (!session_)
    {
        return;
    }
    session_->keys_buffer_.set_key_state(page::keyboard_keypad::KEYBOARD_CAPS_LOCK, pressed);

    if (session_->send_report(&session_->keys_buffer_) != c2usb::result::ok)
    {
        // TODO: the previous report is still pending, track the key state changes
        // and send the latest state from send_report_callback()
    }
}

demo_app::session::session(const hid::session::params& params) : hid::session(params)
{
    receive_report(&out_buffer_);
}

demo_app::session::~session()
{
    set_led(false);
}

void demo_app::session::set_report(report::type type, const std::span<const uint8_t>& data)
{
    // only OUTPUT reports are defined, data[0] is the report ID
    if ((type == report::type::OUTPUT) and !data.empty())
    {
        if ((data[0] == kb_leds_report::ID) and (data.size() == sizeof(kb_leds_report)))
        {
            const auto* out_report = reinterpret_cast<const kb_leds_report*>(data.data());

            // use num_lock and caps_lock flag
            set_led(out_report->leds.test(page::leds::CAPS_LOCK));
        }
        else if (data[0] == raw_out_report::ID)
        {
            // TODO: deal with custom data
        }
    }
    receive_report(&out_buffer_);
}

std::span<const uint8_t>
demo_app::session::get_report(report::selector select,
                              [[maybe_unused]] const std::span<uint8_t>& buffer)
{
    if (select == keys_report::selector())
    {
        return {keys_buffer_.data(), sizeof(keys_buffer_)};
    }
    if (select == mouse_report::selector())
    {
        return {mouse_buffer_.data(), sizeof(mouse_buffer_)};
    }
    if (select == raw_in_report::selector())
    {
        return {raw_in_buffer_.data(), sizeof(raw_in_buffer_)};
    }
    // not typical scenario
    return {};
}
