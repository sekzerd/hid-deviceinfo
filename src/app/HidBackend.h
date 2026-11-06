#ifndef HIDBACKEND_H
#define HIDBACKEND_H

#include "HidDevice.h"
#include "HidTypes.h"

#include <QObject>
#include <QVariantMap>

class DeviceListModel;

/*! Application-facing facade around the HID device layer.
 *
 * Exposed to QML as the `HidBackend` singleton. It owns the currently open
 * device, keeps the device list model up to date and converts between the
 * hex strings used by the UI and raw HID reports.
 */
class HidBackend : public QObject {
  Q_OBJECT
  Q_PROPERTY(DeviceListModel *devices READ devices CONSTANT)
  Q_PROPERTY(
      QVariantMap currentDevice READ currentDevice NOTIFY currentDeviceChanged)

public:
  explicit HidBackend(QObject *parent = nullptr);
  ~HidBackend() override;

  DeviceListModel *devices() const;
  QVariantMap currentDevice() const;

  Q_INVOKABLE void refresh();
  Q_INVOKABLE void refreshByVidPid(const QString &vid, const QString &pid);
  Q_INVOKABLE void openDevice(int row);
  Q_INVOKABLE void closeDevice();

  Q_INVOKABLE int writeHex(const QString &hex);
  Q_INVOKABLE QString readHex(int timeoutMs = 100);

signals:
  void devicesReloaded();
  void currentDeviceChanged();
  void errorOccurred(const QString &message);

private:
  static bool parseHexId(const QString &text, quint16 *value);
  static QByteArray parseHexBytes(const QString &text);
  static QString toHexString(const QByteArray &data);

  void reload(const QVector<HidDeviceInfo> &devices);
  void setCurrentDevice(const QVariantMap &device);
  void reportError(const QString &message);

  DeviceListModel *m_devices = nullptr;
  HidDevice m_device;
  QVariantMap m_currentDevice;
};

#endif // HIDBACKEND_H
