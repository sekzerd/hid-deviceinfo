#include "HidDevice.h"

// windows.h, pulled in by hidapi.h, defines min/max macros that clash with
// std::max.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "hidapi.h"

#include <algorithm>
#include <cstring>
#include <utility>

// This hidapi build uses the ANSI Win32 API (CreateFileA), so paths have to
// be encoded with the local 8-bit code page.
static QByteArray toNativePath(const QString &path) {
  return path.toLocal8Bit();
}

HidDevice::HidDevice() = default;

HidDevice::HidDevice(const QString &path) { open(path); }

HidDevice::~HidDevice() { close(); }

HidDevice::HidDevice(HidDevice &&other) noexcept
    : m_handle(std::exchange(other.m_handle, nullptr)) {}

HidDevice &HidDevice::operator=(HidDevice &&other) noexcept {
  if (this != &other) {
    close();
    m_handle = std::exchange(other.m_handle, nullptr);
  }
  return *this;
}

bool HidDevice::open(const QString &path) {
  close();
  if (path.isEmpty()) {
    return false;
  }
  m_handle = hid_open_path(toNativePath(path).constData());
  return m_handle != nullptr;
}

void HidDevice::close() {
  if (m_handle) {
    hid_close(m_handle);
    m_handle = nullptr;
  }
}

bool HidDevice::isOpen() const { return m_handle != nullptr; }

int HidDevice::write(const QByteArray &data) {
  if (!m_handle || data.isEmpty()) {
    return -1;
  }
  return hid_write(m_handle,
                   reinterpret_cast<const unsigned char *>(data.constData()),
                   static_cast<size_t>(data.size()));
}

int HidDevice::sendFeatureReport(const QByteArray &data) {
  if (!m_handle || data.isEmpty()) {
    return -1;
  }

  const int reportLength =
      std::max(static_cast<int>(m_handle->feature_report_length), data.size());
  QByteArray buffer(reportLength, '\0');
  std::memcpy(buffer.data(), data.constData(),
              static_cast<size_t>(data.size()));

  return hid_send_feature_report(
      m_handle, reinterpret_cast<const unsigned char *>(buffer.constData()),
      static_cast<size_t>(buffer.size()));
}

QByteArray HidDevice::read(int timeoutMs) {
  if (!m_handle) {
    return {};
  }

  int length = static_cast<int>(m_handle->input_report_length);
  if (length <= 0) {
    length = 64;
  }

  QByteArray buffer(length, Qt::Uninitialized);
  const int received = hid_read_timeout(
      m_handle, reinterpret_cast<unsigned char *>(buffer.data()),
      static_cast<size_t>(buffer.size()), timeoutMs);
  if (received <= 0) {
    return {};
  }
  buffer.resize(received);
  return buffer;
}

QByteArray HidDevice::getFeatureReport(int length) {
  if (!m_handle || length <= 0) {
    return {};
  }

  QByteArray buffer(length, Qt::Uninitialized);
  const int received = hid_get_feature_report(
      m_handle, reinterpret_cast<unsigned char *>(buffer.data()),
      static_cast<size_t>(buffer.size()));
  if (received <= 0) {
    return {};
  }
  buffer.resize(received);
  return buffer;
}

HidReportInfo HidDevice::reportInfo() const {
  HidReportInfo info;
  if (!m_handle) {
    return info;
  }
  info.inputReportLength = static_cast<int>(m_handle->input_report_length);
  info.outputReportLength = static_cast<int>(m_handle->output_report_length);
  info.featureReportLength = static_cast<int>(m_handle->feature_report_length);
  return info;
}

QString HidDevice::errorString() const {
  const wchar_t *message = m_handle ? hid_error(m_handle) : nullptr;
  return message ? QString::fromWCharArray(message) : QString();
}

bool HidDevice::isOpenable(const QString &path) {
  if (path.isEmpty()) {
    return false;
  }
  hid_device *handle = hid_open_path(toNativePath(path).constData());
  if (!handle) {
    return false;
  }
  hid_close(handle);
  return true;
}
