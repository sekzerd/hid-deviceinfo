#include "AppConfig.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace {
constexpr auto kFileName = "config.ini";
}

AppConfig::AppConfig(QObject *parent) : QObject(parent) { load(); }

QString AppConfig::vid() const { return m_vid; }

void AppConfig::setVid(const QString &value) {
  if (m_vid == value) {
    return;
  }
  m_vid = value;
  emit vidChanged();
}

QString AppConfig::pid() const { return m_pid; }

void AppConfig::setPid(const QString &value) {
  if (m_pid == value) {
    return;
  }
  m_pid = value;
  emit pidChanged();
}

QString AppConfig::writeBuffer() const { return m_writeBuffer; }

void AppConfig::setWriteBuffer(const QString &value) {
  if (m_writeBuffer == value) {
    return;
  }
  m_writeBuffer = value;
  emit writeBufferChanged();
}

QString AppConfig::readBuffer() const { return m_readBuffer; }

void AppConfig::setReadBuffer(const QString &value) {
  if (m_readBuffer == value) {
    return;
  }
  m_readBuffer = value;
  emit readBufferChanged();
}

bool AppConfig::darkMode() const { return m_darkMode; }

void AppConfig::setDarkMode(bool value) {
  if (m_darkMode == value) {
    return;
  }
  m_darkMode = value;
  emit darkModeChanged();
}

QString AppConfig::language() const { return m_language; }

void AppConfig::setLanguage(const QString &value) {
  const QString normalized =
      value.startsWith(QStringLiteral("zh"), Qt::CaseInsensitive)
          ? QStringLiteral("zh")
          : QStringLiteral("en");
  if (m_language == normalized) {
    return;
  }
  m_language = normalized;
  emit languageChanged();
}

void AppConfig::load() {
  // Fall back to the file used by older builds so existing settings survive
  // the move to the standard configuration location.
  QString path = configFilePath();
  if (!QFile::exists(path)) {
    const QString legacyPath = legacyConfigFilePath();
    if (QFile::exists(legacyPath)) {
      path = legacyPath;
    }
  }

  QSettings settings(path, QSettings::IniFormat);
  setVid(settings.value(QStringLiteral("vid"), m_vid).toString());
  setPid(settings.value(QStringLiteral("pid"), m_pid).toString());
  setWriteBuffer(
      settings.value(QStringLiteral("write_buffer"), QString()).toString());
  setReadBuffer(
      settings.value(QStringLiteral("read_buffer"), QString()).toString());
  if (settings.contains(QStringLiteral("dark_mode"))) {
    setDarkMode(settings.value(QStringLiteral("dark_mode")).toBool());
  } else {
    setDarkMode(systemPrefersDark());
  }
  setLanguage(
      settings.value(QStringLiteral("language"), m_language).toString());
}

void AppConfig::save() {
  const QString path = configFilePath();
  QDir().mkpath(QFileInfo(path).absolutePath());

  QSettings settings(path, QSettings::IniFormat);
  settings.setValue(QStringLiteral("vid"), m_vid);
  settings.setValue(QStringLiteral("pid"), m_pid);
  settings.setValue(QStringLiteral("write_buffer"), m_writeBuffer);
  settings.setValue(QStringLiteral("read_buffer"), m_readBuffer);
  settings.setValue(QStringLiteral("dark_mode"), m_darkMode);
  settings.setValue(QStringLiteral("language"), m_language);
  settings.sync();
}

QString AppConfig::configFilePath() {
  const QString dir =
      QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  if (dir.isEmpty()) {
    return QDir::current().filePath(kFileName);
  }
  return QDir(dir).filePath(kFileName);
}

QString AppConfig::legacyConfigFilePath() {
  return QDir(QDir::homePath()).filePath(QStringLiteral("sino_timesync.ini"));
}

bool AppConfig::systemPrefersDark() {
#ifdef Q_OS_WIN
  QSettings registry(
      QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\"
                     "CurrentVersion\\Themes\\Personalize"),
      QSettings::NativeFormat);
  return registry.value(QStringLiteral("AppsUseLightTheme"), 1).toInt() == 0;
#else
  return false;
#endif
}
