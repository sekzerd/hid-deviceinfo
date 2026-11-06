#include "AppConfig.h"
#include "DeviceListModel.h"
#include "HidBackend.h"
#include "HidEnumerator.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QtQml/qqml.h>

#include <cstdio>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <dwmapi.h>
#include <windows.h>
#endif

namespace {
void dumpDevices() {
  const QVector<HidDeviceInfo> devices = HidEnumerator::enumerate();
  std::printf("found %d device(s)\n", static_cast<int>(devices.size()));
  for (const HidDeviceInfo &device : devices) {
    std::printf("%04X:%04X  iface=%d  %s  %s\n", device.vendorId,
                device.productId, device.interfaceNumber,
                device.product.toLocal8Bit().constData(),
                device.path.toLocal8Bit().constData());
  }
}

void applyTitleBarTheme(QQuickWindow *window, bool dark) {
#ifdef Q_OS_WIN
  if (!window) {
    return;
  }
  const HWND handle = reinterpret_cast<HWND>(window->winId());
  const BOOL enabled = dark ? TRUE : FALSE;
  // DWMWA_USE_IMMERSIVE_DARK_MODE is 20 on Windows 10 2004+, 19 before that.
  if (FAILED(DwmSetWindowAttribute(handle, 20, &enabled, sizeof(enabled)))) {
    DwmSetWindowAttribute(handle, 19, &enabled, sizeof(enabled));
  }
#else
  Q_UNUSED(window);
  Q_UNUSED(dark);
#endif
}
} // namespace

int main(int argc, char *argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
  QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif

  QGuiApplication app(argc, argv);

  QCoreApplication::setOrganizationName(QStringLiteral("hid-deviceinfo"));
  QCoreApplication::setApplicationName(QStringLiteral("hid-deviceinfo"));
  QCoreApplication::setApplicationVersion(QStringLiteral("0.0.1"));

  // Diagnostic helper: list the detected HID devices and exit.
  if (app.arguments().contains(QStringLiteral("--dump-devices"))) {
    dumpDevices();
    return 0;
  }

  // Both objects outlive the engine so they can be registered as QML
  // singleton instances.
  AppConfig config;
  HidBackend backend;

  qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/theme/Theme.qml")),
                           "HidTool", 1, 0, "Theme");
  qmlRegisterSingletonInstance("HidTool", 1, 0, "AppConfig", &config);
  qmlRegisterSingletonInstance("HidTool", 1, 0, "HidBackend", &backend);
  qmlRegisterUncreatableType<DeviceListModel>(
      "HidTool", 1, 0, "DeviceListModel",
      QStringLiteral("DeviceListModel is owned by HidBackend"));

  QQmlApplicationEngine engine;

  const QUrl url(QStringLiteral("qrc:/qml/main.qml"));
  QObject::connect(
      &engine, &QQmlApplicationEngine::objectCreated, &app,
      [url](QObject *object, const QUrl &objectUrl) {
        if (!object && url == objectUrl) {
          QCoreApplication::exit(-1);
        }
      },
      Qt::QueuedConnection);

  engine.load(url);

  if (!engine.rootObjects().isEmpty()) {
    auto *window =
        qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (window) {
      applyTitleBarTheme(window, config.darkMode());
      QObject::connect(
          &config, &AppConfig::darkModeChanged, window,
          [window, &config] { applyTitleBarTheme(window, config.darkMode()); });
    }
  }

  return app.exec();
}
