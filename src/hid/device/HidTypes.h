#ifndef HIDTYPES_H
#define HIDTYPES_H

#include <QMetaType>
#include <QString>
#include <QVector>

/*! Static description of a HID device as reported by the OS. */
struct HidDeviceInfo {
  QString path;
  quint16 vendorId = 0;
  quint16 productId = 0;
  quint16 releaseNumber = 0;
  quint16 usagePage = 0;
  quint16 usage = 0;
  int interfaceNumber = -1;
  QString serialNumber;
  QString manufacturer;
  QString product;

  bool isValid() const { return !path.isEmpty(); }
};

/*! Report sizes that only become available once a device is open. */
struct HidReportInfo {
  int inputReportLength = 0;
  int outputReportLength = 0;
  int featureReportLength = 0;
};

Q_DECLARE_METATYPE(HidDeviceInfo)
Q_DECLARE_METATYPE(HidReportInfo)
Q_DECLARE_METATYPE(QVector<HidDeviceInfo>)

#endif // HIDTYPES_H
