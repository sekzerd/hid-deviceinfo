#include "HidBackend.h"

#include "DeviceListModel.h"
#include "HidEnumerator.h"

#include <QDebug>

HidBackend::HidBackend(QObject *parent)
    : QObject(parent), m_devices(new DeviceListModel(this)) {}

HidBackend::~HidBackend() { m_device.close(); }

DeviceListModel *HidBackend::devices() const { return m_devices; }

QVariantMap HidBackend::currentDevice() const { return m_currentDevice; }

void HidBackend::refresh() { reload(HidEnumerator::enumerate()); }

void HidBackend::refreshByVidPid(const QString &vid, const QString &pid) {
  quint16 vidValue = 0;
  quint16 pidValue = 0;
  if (!parseHexId(vid, &vidValue) || !parseHexId(pid, &pidValue)) {
    reportError(tr("Invalid VID/PID: %1 / %2").arg(vid, pid));
    return;
  }
  reload(HidEnumerator::enumerateByVidPid(vidValue, pidValue));
}

void HidBackend::openDevice(int row) {
  const HidDeviceInfo *info = m_devices->deviceAt(row);
  if (!info) {
    closeDevice();
    reportError(tr("No device available"));
    return;
  }

  if (!m_device.open(info->path)) {
    closeDevice();
    reportError(tr("Failed to open device: %1").arg(info->path));
    return;
  }

  const HidReportInfo report = m_device.reportInfo();

  QVariantMap device;
  device.insert(QStringLiteral("path"), info->path);
  device.insert(QStringLiteral("vendorId"), info->vendorId);
  device.insert(QStringLiteral("productId"), info->productId);
  device.insert(QStringLiteral("releaseNumber"), info->releaseNumber);
  device.insert(QStringLiteral("usagePage"), info->usagePage);
  device.insert(QStringLiteral("usage"), info->usage);
  device.insert(QStringLiteral("interfaceNumber"), info->interfaceNumber);
  device.insert(QStringLiteral("serialNumber"), info->serialNumber);
  device.insert(QStringLiteral("manufacturer"), info->manufacturer);
  device.insert(QStringLiteral("product"), info->product);
  device.insert(QStringLiteral("inputReportLength"), report.inputReportLength);
  device.insert(QStringLiteral("outputReportLength"),
                report.outputReportLength);
  device.insert(QStringLiteral("featureReportLength"),
                report.featureReportLength);
  setCurrentDevice(device);
}

void HidBackend::closeDevice() {
  if (!m_device.isOpen() && m_currentDevice.isEmpty()) {
    return;
  }
  m_device.close();
  setCurrentDevice({});
}

int HidBackend::writeHex(const QString &hex) {
  const QByteArray data = parseHexBytes(hex);
  if (data.isEmpty()) {
    reportError(tr("The data to send is empty or not valid hexadecimal"));
    return -1;
  }

  const int written = m_device.write(data);
  if (written < 0) {
    const QString detail = m_device.errorString();
    reportError(detail.isEmpty() ? tr("Write failed")
                                 : tr("Write failed: %1").arg(detail));
  }
  return written;
}

QString HidBackend::readHex(int timeoutMs) {
  return toHexString(m_device.read(timeoutMs));
}

void HidBackend::reload(const QVector<HidDeviceInfo> &devices) {
  m_devices->setDevices(devices);
  if (devices.isEmpty()) {
    closeDevice();
  }
  emit devicesReloaded();
}

void HidBackend::setCurrentDevice(const QVariantMap &device) {
  m_currentDevice = device;
  emit currentDeviceChanged();
}

void HidBackend::reportError(const QString &message) {
  qWarning().noquote() << "[HidBackend]" << message;
  emit errorOccurred(message);
}

bool HidBackend::parseHexId(const QString &text, quint16 *value) {
  QString cleaned = text.trimmed();
  if (cleaned.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
    cleaned.remove(0, 2);
  }
  if (cleaned.isEmpty()) {
    return false;
  }

  bool ok = false;
  const uint parsed = cleaned.toUInt(&ok, 16);
  if (!ok || parsed > 0xFFFF) {
    return false;
  }
  *value = static_cast<quint16>(parsed);
  return true;
}

QByteArray HidBackend::parseHexBytes(const QString &text) {
  QString cleaned;
  cleaned.reserve(text.size());
  for (const QChar ch : text) {
    if (ch.isSpace() || ch == QLatin1Char(',') || ch == QLatin1Char(':') ||
        ch == QLatin1Char('-')) {
      continue;
    }
    cleaned.append(ch);
  }
  cleaned.remove(QStringLiteral("0x"), Qt::CaseInsensitive);

  if (cleaned.isEmpty()) {
    return {};
  }
  if (cleaned.size() % 2 != 0) {
    cleaned.prepend(QLatin1Char('0'));
  }
  return QByteArray::fromHex(cleaned.toLatin1());
}

QString HidBackend::toHexString(const QByteArray &data) {
  if (data.isEmpty()) {
    return {};
  }
  return QString::fromLatin1(data.toHex(' ')).toUpper();
}
