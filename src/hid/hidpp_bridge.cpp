#include "hid/hidpp_bridge.h"

#include <hidpp/hidpp.hpp>

#include <exception>
#include <string_view>
#include <system_error>
#include <utility>

namespace hidpp_bridge {
namespace {

void describe(const std::error_code& code, std::string_view context, std::string* error) {
    if (!error) {
        return;
    }
    std::string message(context);
    if (!message.empty()) {
        message += ": ";
    }
    message += code.message();
    *error = std::move(message);
}

void describe(const hidpp::error& failure, std::string* error) {
    if (error) {
        *error = failure.what();
    }
}

void describe(const std::exception& failure, std::string* error) {
    if (error) {
        *error = failure.what();
    }
}

} // namespace

struct Library::Impl {
    struct Entry {
        std::size_t device{0};
        std::size_t endpoint{0};
    };

    std::vector<hidpp::device> devices;
    std::vector<Entry> entries;
    std::vector<CollectionInfo> infos;

    hidpp::endpoint* endpoint_at(std::size_t index) {
        if (index >= entries.size()) {
            return nullptr;
        }
        const Entry& entry = entries[index];
        if (entry.device >= devices.size()) {
            return nullptr;
        }
        hidpp::device& device = devices[entry.device];
        if (entry.endpoint >= device.endpoints.size()) {
            return nullptr;
        }
        return &device.endpoints[entry.endpoint];
    }

    const hidpp::endpoint* endpoint_at(std::size_t index) const {
        return const_cast<Impl*>(this)->endpoint_at(index);
    }
};

Library::Library() : impl_(std::make_unique<Impl>()) {}

Library::~Library() = default;

bool Library::refresh(std::string* error) {
    impl_->entries.clear();
    impl_->infos.clear();
    impl_->devices.clear();

    std::error_code ec;
    std::vector<hidpp::device> devices = hidpp::enumerate(ec);
    if (ec) {
        describe(ec, "enumerate HID devices", error);
        return false;
    }

    impl_->entries.reserve(devices.size() * 2);
    for (hidpp::device& device : devices) {
        const std::size_t device_index = impl_->devices.size();
        for (std::size_t i = 0; i < device.endpoints.size(); ++i) {
            const hidpp::endpoint& endpoint = device.endpoints[i];

            Impl::Entry entry;
            entry.device = device_index;
            entry.endpoint = i;
            impl_->entries.push_back(entry);

            CollectionInfo info;
            info.vendor_id = device.vendor_id;
            info.product_id = device.product_id;
            info.release_number = device.release_number;
            info.version_number = device.version_number;
            info.interface_number = device.interface_number;
            info.product = device.product;
            info.manufacturer = device.manufacturer;
            info.serial_number = device.serial_number;
            info.usage_page = endpoint.usage_page;
            info.usage = endpoint.usage;
            info.input_length = endpoint.input_length;
            info.output_length = endpoint.output_length;
            info.feature_length = endpoint.feature_length;
            info.path = endpoint.path;
            impl_->infos.push_back(std::move(info));
        }
        impl_->devices.push_back(std::move(device));
    }

    if (error) {
        error->clear();
    }
    return true;
}

const std::vector<CollectionInfo>& Library::collections() const {
    return impl_->infos;
}

bool Library::open(std::size_t index, std::string* error) {
    hidpp::endpoint* endpoint = impl_->endpoint_at(index);
    if (!endpoint) {
        if (error) {
            *error = "no such collection";
        }
        return false;
    }
    if (endpoint->is_open()) {
        if (error) {
            error->clear();
        }
        return true;
    }

    std::error_code ec;
    endpoint->open({}, ec);
    if (ec) {
        describe(ec, "open collection", error);
        return false;
    }
    if (error) {
        error->clear();
    }
    return true;
}

void Library::close(std::size_t index) {
    if (hidpp::endpoint* endpoint = impl_->endpoint_at(index)) {
        endpoint->close();
    }
}

bool Library::is_open(std::size_t index) const {
    const hidpp::endpoint* endpoint = impl_->endpoint_at(index);
    return endpoint != nullptr && endpoint->is_open();
}

int Library::write(std::size_t index, std::span<const std::uint8_t> report,
                   std::string* error) {
    hidpp::endpoint* endpoint = impl_->endpoint_at(index);
    if (!endpoint) {
        if (error) {
            *error = "no such collection";
        }
        return -1;
    }
    if (!endpoint->has_output_report()) {
        if (error) {
            *error = "this collection has no output report";
        }
        return -1;
    }

    try {
        const std::span<const std::byte> bytes(
            reinterpret_cast<const std::byte*>(report.data()), report.size());
        const std::size_t written = endpoint->write_report(bytes);
        if (error) {
            error->clear();
        }
        return static_cast<int>(written);
    } catch (const hidpp::error& failure) {
        describe(failure, error);
        return -1;
    } catch (const std::exception& failure) {
        describe(failure, error);
        return -1;
    }
}

ReadStatus Library::read(std::size_t index, std::chrono::milliseconds timeout,
                         std::vector<std::uint8_t>* report, std::string* error) {
    hidpp::endpoint* endpoint = impl_->endpoint_at(index);
    if (!endpoint) {
        if (error) {
            *error = "no such collection";
        }
        return ReadStatus::error;
    }
    if (!endpoint->has_input_report()) {
        if (error) {
            *error = "this collection has no input report";
        }
        return ReadStatus::error;
    }

    try {
        const std::vector<std::byte> bytes = endpoint->read_report(timeout);
        if (report) {
            report->resize(bytes.size());
            for (std::size_t i = 0; i < bytes.size(); ++i) {
                (*report)[i] = static_cast<std::uint8_t>(std::to_integer<int>(bytes[i]));
            }
        }
        if (error) {
            error->clear();
        }
        return ReadStatus::ok;
    } catch (const hidpp::error& failure) {
        if (failure.code() == hidpp::errc::timeout) {
            if (error) {
                error->clear();
            }
            return ReadStatus::timeout;
        }
        describe(failure, error);
        return ReadStatus::error;
    } catch (const std::exception& failure) {
        describe(failure, error);
        return ReadStatus::error;
    }
}

} // namespace hidpp_bridge
