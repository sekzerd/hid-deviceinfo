// Bridge between hidpp and the rest of the application.
//
// hidpp reports every failure by throwing `hidpp::error`, while the UI layer
// (KerneTile / KTUI) is built with exceptions and RTTI switched off. This
// header is the only thing the UI sees: plain data, plain status codes, and a
// pimpl that keeps the hidpp types out of reach. hidpp_bridge.cpp is the only
// translation unit compiled with C++ exceptions enabled.
#ifndef HIDPP_BRIDGE_H
#define HIDPP_BRIDGE_H

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace hidpp_bridge {

// One openable HID collection (a top level collection on Windows) together
// with everything the UI displays about it.
struct CollectionInfo {
    std::uint16_t vendor_id{0};
    std::uint16_t product_id{0};
    std::uint16_t release_number{0};
    std::uint16_t version_number{0};
    std::uint16_t usage_page{0};
    std::uint16_t usage{0};
    std::uint16_t input_length{0};
    std::uint16_t output_length{0};
    std::uint16_t feature_length{0};
    int interface_number{-1};
    std::string path;
    std::string product;
    std::string manufacturer;
    std::string serial_number;
};

enum class ReadStatus {
    ok,
    timeout,
    error,
};

// Owns the enumeration result and the open handles. Not copyable: endpoints
// own OS handles.
class Library {
public:
    Library();
    ~Library();
    Library(const Library&) = delete;
    Library& operator=(const Library&) = delete;

    // Re-enumerates every HID device of the system. Open handles are dropped.
    // Returns false and fills `error` when the backend fails as a whole.
    bool refresh(std::string* error);

    [[nodiscard]] const std::vector<CollectionInfo>& collections() const;

    bool open(std::size_t index, std::string* error);
    void close(std::size_t index);
    [[nodiscard]] bool is_open(std::size_t index) const;

    // Writes one output report; the first byte is the report ID. Returns the
    // number of bytes written, or -1 with `error` filled in.
    int write(std::size_t index, std::span<const std::uint8_t> report, std::string* error);

    // Reads one input report. The report keeps its leading report ID byte.
    ReadStatus read(std::size_t index, std::chrono::milliseconds timeout,
                    std::vector<std::uint8_t>* report, std::string* error);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace hidpp_bridge

#endif // HIDPP_BRIDGE_H
