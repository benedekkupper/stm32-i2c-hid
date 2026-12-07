// SPDX-License-Identifier: MPL-2.0
/// @file
///
/// @author Benedek Kupper
/// @date   2024
#pragma once

#include <optional>
#include "hid/app/keyboard.hpp"
#include "hid/app/mouse.hpp"
#include "hid/app/opaque.hpp"
#include "hid/application.hpp"
#include "hid/report_protocol.hpp"

namespace hid::page
{
enum class custom_page : uint8_t;
template <>
constexpr inline auto get_info<custom_page>()
{
    return info(0xFF00, 0x0003, "Custom",
                [](hid::usage_id_t id) { return id ? "Custom {}" : nullptr; });
}
enum class custom_page : uint8_t
{
    APPLICATION = 0x0001,
    IN_DATA = 0x0002,
    OUT_DATA = 0x0003,
};
} // namespace hid::page

namespace hid
{
class demo_app : public hid::application
{
    enum report_ids : uint8_t
    {
        KEYBOARD = 1,
        MOUSE = 2,
        OPAQUE = 3,
        MAX = OPAQUE
    };

  public:
    using keys_report = app::keyboard::keys_input_report<report_ids::KEYBOARD>;
    using kb_leds_report = app::keyboard::output_report<report_ids::KEYBOARD>;
    using mouse_report = app::mouse::pointer_report<report_ids::MOUSE>;
    using raw_in_report = app::opaque::report<32, report::type::INPUT, report_ids::OPAQUE>;
    using raw_out_report = app::opaque::report<32, report::type::OUTPUT, report_ids::OPAQUE>;

    /// @brief  The state of a single connection to the host.
    class session : public hid::session
    {
      public:
        explicit session(const hid::session::params& params);
        ~session() override;

        void set_report(report::type type, const std::span<const uint8_t>& data) override;
        std::span<const uint8_t> get_report(report::selector select,
                                            const std::span<uint8_t>& buffer) override;

      private:
        friend class demo_app;
        keys_report keys_buffer_{};
        mouse_report mouse_buffer_{};
        raw_in_report raw_in_buffer_{};
        // receives all OUTPUT reports, so it's sized for the largest one
        raw_out_report out_buffer_{};
    };

    static demo_app& instance();

    void button_state_change(bool pressed);

  private:
    static constexpr auto report_descriptor()
    {
        using namespace hid::rdf;
        using namespace hid::page;
        // clang-format off
        return descriptor(
            // first application: standard keyboard
            hid::app::keyboard::app_report_descriptor<report_ids::KEYBOARD>(),

            // second application: standard mouse
            hid::app::mouse::app_report_descriptor<report_ids::MOUSE>(),

            // third application: raw data
            usage_extended(custom_page::APPLICATION),
            collection::application(
                hid::app::opaque::report_descriptor<raw_in_report>(custom_page::IN_DATA),

                hid::app::opaque::report_descriptor<raw_out_report>(custom_page::OUT_DATA)
            )
        );
        // clang-format on
    }

  public:
    /// @brief  The report protocol of the application, available at compile time,
    ///         e.g. for sizing transport buffers.
    static constexpr hid::report_protocol report_protocol()
    {
        return hid::report_protocol::from_descriptor<report_descriptor()>();
    }

  private:
    demo_app() : application(report_protocol()) {}

    hid::session& start(const hid::session::params& params) override;
    void stop(hid::session& sess) override;

    std::optional<session> session_{};
};

} // namespace hid
