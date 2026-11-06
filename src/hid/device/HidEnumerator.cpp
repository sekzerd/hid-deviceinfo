#include "HidEnumerator.h"

#include "HidDevice.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "hidapi.h"

namespace {
QString fromWide(const wchar_t *text) {
  return text ? QString::fromWCharArray(text) : QString();
}
} // namespace

QVector<HidDeviceInfo> HidEnumerator::enumerate(bool onlyOpenable) {
  return enumerateByVidPid(0, 0, onlyOpenable);
}

QVector<HidDeviceInfo> HidEnumerator::enumerateByVidPid(quint16 vendorId,
                                                        quint16 productId,
                                                        bool onlyOpenable) {
  QVector<HidDeviceInfo> devices;

  hid_device_info *head = hid_enumerate(vendorId, productId);
  for (hid_device_info *cur = head; cur != nullptr; cur = cur->next) {
    if (!cur->path) {
      continue;
    }
    HidDeviceInfo info = toInfo(*cur);
    if (onlyOpenable && !HidDevice::isOpenable(info.path)) {
      continue;
    }
    devices.push_back(info);
  }
  hid_free_enumeration(head);

  return devices;
}

HidDeviceInfo HidEnumerator::toInfo(const hid_device_info &source) {
  HidDeviceInfo info;
  info.path = QString::fromLocal8Bit(source.path);
  info.vendorId = source.vendor_id;
  info.productId = source.product_id;
  info.releaseNumber = source.release_number;
  info.usagePage = source.usage_page;
  info.usage = source.usage;
  info.interfaceNumber = source.interface_number;
  info.serialNumber = fromWide(source.serial_number);
  info.manufacturer = fromWide(source.manufacturer_string);
  info.product = fromWide(source.product_string);
  return info;
}
