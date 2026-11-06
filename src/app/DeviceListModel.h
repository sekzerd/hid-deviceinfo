#ifndef DEVICELISTMODEL_H
#define DEVICELISTMODEL_H

#include "HidTypes.h"

#include <QAbstractListModel>
#include <QVector>

/*! QML-friendly list model exposing the enumerated HID devices. */
class DeviceListModel : public QAbstractListModel {
  Q_OBJECT
  Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
  enum Role {
    PathRole = Qt::UserRole + 1,
    VendorIdRole,
    ProductIdRole,
    ReleaseNumberRole,
    UsagePageRole,
    UsageRole,
    InterfaceNumberRole,
    SerialNumberRole,
    ManufacturerRole,
    ProductRole,
  };
  Q_ENUM(Role)

  explicit DeviceListModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index,
                int role = Qt::DisplayRole) const override;
  QHash<int, QByteArray> roleNames() const override;

  int count() const;

  void setDevices(const QVector<HidDeviceInfo> &devices);
  const HidDeviceInfo *deviceAt(int row) const;

signals:
  void countChanged();

private:
  QVector<HidDeviceInfo> m_devices;
};

Q_DECLARE_METATYPE(DeviceListModel *)

#endif // DEVICELISTMODEL_H
