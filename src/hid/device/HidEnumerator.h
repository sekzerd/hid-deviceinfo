#ifndef HIDENUMERATOR_H
#define HIDENUMERATOR_H

#include "HidTypes.h"

struct hid_device_info;

/*! Enumerates HID devices without exposing hidapi types to callers. */
class HidEnumerator {
public:
  /*! Lists all HID devices.
   *
   * \a onlyOpenable mirrors the historical behaviour of the tool: devices
   * that cannot be opened by the current user are hidden, which filters out
   * interfaces such as the system keyboard/mouse.
   */
  static QVector<HidDeviceInfo> enumerate(bool onlyOpenable = true);

  static QVector<HidDeviceInfo> enumerateByVidPid(quint16 vendorId,
                                                  quint16 productId,
                                                  bool onlyOpenable = true);

private:
  static HidDeviceInfo toInfo(const hid_device_info &source);
};

#endif // HIDENUMERATOR_H
