#include "DeviceListModel.h"

DeviceListModel::DeviceListModel(QObject *parent)
    : QAbstractListModel(parent) {}

int DeviceListModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : m_devices.size();
}

QVariant DeviceListModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= m_devices.size()) {
    return {};
  }

  const HidDeviceInfo &device = m_devices.at(index.row());
  switch (role) {
  case PathRole:
    return device.path;
  case VendorIdRole:
    return device.vendorId;
  case ProductIdRole:
    return device.productId;
  case ReleaseNumberRole:
    return device.releaseNumber;
  case UsagePageRole:
    return device.usagePage;
  case UsageRole:
    return device.usage;
  case InterfaceNumberRole:
    return device.interfaceNumber;
  case SerialNumberRole:
    return device.serialNumber;
  case ManufacturerRole:
    return device.manufacturer;
  case ProductRole:
    return device.product;
  default:
    return {};
  }
}

QHash<int, QByteArray> DeviceListModel::roleNames() const {
  return {
      {PathRole, "path"},
      {VendorIdRole, "vendorId"},
      {ProductIdRole, "productId"},
      {ReleaseNumberRole, "releaseNumber"},
      {UsagePageRole, "usagePage"},
      {UsageRole, "usage"},
      {InterfaceNumberRole, "interfaceNumber"},
      {SerialNumberRole, "serialNumber"},
      {ManufacturerRole, "manufacturer"},
      {ProductRole, "product"},
  };
}

int DeviceListModel::count() const { return m_devices.size(); }

void DeviceListModel::setDevices(const QVector<HidDeviceInfo> &devices) {
  beginResetModel();
  m_devices = devices;
  endResetModel();
  emit countChanged();
}

const HidDeviceInfo *DeviceListModel::deviceAt(int row) const {
  if (row < 0 || row >= m_devices.size()) {
    return nullptr;
  }
  return &m_devices.at(row);
}
