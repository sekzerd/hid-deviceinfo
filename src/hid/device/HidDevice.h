#ifndef HIDDEVICE_H
#define HIDDEVICE_H

#include "HidTypes.h"

#include <QByteArray>
#include <QString>

struct hid_device_;

/*! RAII wrapper around a hidapi device handle.
 *
 * All HID I/O of the application goes through this class so that no user
 * code has to deal with raw hidapi pointers or manual hid_close() calls.
 */
class HidDevice {
public:
  HidDevice();
  explicit HidDevice(const QString &path);
  ~HidDevice();

  HidDevice(const HidDevice &) = delete;
  HidDevice &operator=(const HidDevice &) = delete;

  HidDevice(HidDevice &&other) noexcept;
  HidDevice &operator=(HidDevice &&other) noexcept;

  bool open(const QString &path);
  void close();
  bool isOpen() const;

  int write(const QByteArray &data);
  int sendFeatureReport(const QByteArray &data);

  /*! Returns the bytes read, or an empty array on timeout/error. */
  QByteArray read(int timeoutMs);
  QByteArray getFeatureReport(int length);

  HidReportInfo reportInfo() const;

  /*! Last hidapi error message for this handle, if any. */
  QString errorString() const;

  /*! Checks whether the device behind \a path can be opened. */
  static bool isOpenable(const QString &path);

private:
  hid_device_ *m_handle = nullptr;
};

#endif // HIDDEVICE_H
