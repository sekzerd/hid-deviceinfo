#include "AppConfig.h"
#include "DeviceListModel.h"
#include "HidBackend.h"
#include "HidEnumerator.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QTranslator>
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

  // English is the QML source language, so the UI defaults to it. Only the
  // Chinese translation is bundled (see lrelease/embed_translations in
  // app.pro), and it is installed on demand.
  QTranslator translator;
  const auto applyLanguage = [&translator](const QString &language) {
    QCoreApplication::removeTranslator(&translator);
    if (language.startsWith(QStringLiteral("zh"), Qt::CaseInsensitive) &&
        translator.load(QStringLiteral(":/i18n/hid_deviceinfo_zh_CN.qm"))) {
      QCoreApplication::installTranslator(&translator);
    }
  };
  applyLanguage(config.language());

  qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/theme/Theme.qml")),
                           "HidTool", 1, 0, "Theme");
  qmlRegisterSingletonInstance("HidTool", 1, 0, "AppConfig", &config);
  qmlRegisterSingletonInstance("HidTool", 1, 0, "HidBackend", &backend);
  qmlRegisterUncreatableType<DeviceListModel>(
      "HidTool", 1, 0, "DeviceListModel",
      QStringLiteral("DeviceListModel is owned by HidBackend"));

  // Render the QML scene through the GPU (scene graph / OpenGL) instead of
  // letting a static Qt build silently fall back to the software rasterizer
  // when no hardware backend can be resolved at runtime.
  QQuickWindow::setSceneGraphBackend(QSGRendererInterface::OpenGL);

  // Keep the scene graph render loop on its own thread so QML animations stay
  // smooth while the GUI thread is busy polling HID reports. The default is
  // already threaded on Windows; set it explicitly so a polluted environment
  // cannot downgrade the UI to the single-threaded loop.
  if (qEnvironmentVariableIsEmpty("QSG_RENDER_LOOP")) {
    qputenv("QSG_RENDER_LOOP", "threaded");
  }

  QQmlApplicationEngine engine;

  // Re-evaluate every qsTr() binding after the translator changes; the scene
  // graph picks the new strings up on the next frame without a reload.
  QObject::connect(&config, &AppConfig::languageChanged, &engine,
                   [&engine, &config, &applyLanguage] {
                     applyLanguage(config.language());
                     engine.retranslate();
                   });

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
