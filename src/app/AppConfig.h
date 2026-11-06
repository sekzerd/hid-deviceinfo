#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QObject>
#include <QString>

/*! Persisted user settings, exposed to QML as the `AppConfig` singleton. */
class AppConfig : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString vid READ vid WRITE setVid NOTIFY vidChanged)
  Q_PROPERTY(QString pid READ pid WRITE setPid NOTIFY pidChanged)
  Q_PROPERTY(QString writeBuffer READ writeBuffer WRITE setWriteBuffer NOTIFY
                 writeBufferChanged)
  Q_PROPERTY(QString readBuffer READ readBuffer WRITE setReadBuffer NOTIFY
                 readBufferChanged)
  Q_PROPERTY(
      bool darkMode READ darkMode WRITE setDarkMode NOTIFY darkModeChanged)
  Q_PROPERTY(
      QString language READ language WRITE setLanguage NOTIFY languageChanged)

public:
  explicit AppConfig(QObject *parent = nullptr);

  QString vid() const;
  void setVid(const QString &value);

  QString pid() const;
  void setPid(const QString &value);

  QString writeBuffer() const;
  void setWriteBuffer(const QString &value);

  QString readBuffer() const;
  void setReadBuffer(const QString &value);

  bool darkMode() const;
  void setDarkMode(bool value);

  /*! UI language: "en" (source language, default) or "zh". */
  QString language() const;
  void setLanguage(const QString &value);

  Q_INVOKABLE void load();
  Q_INVOKABLE void save();

signals:
  void vidChanged();
  void pidChanged();
  void writeBufferChanged();
  void readBufferChanged();
  void darkModeChanged();
  void languageChanged();

private:
  static QString configFilePath();
  static QString legacyConfigFilePath();
  static bool systemPrefersDark();

  QString m_vid = QStringLiteral("0x258A");
  QString m_pid = QStringLiteral("0x0138");
  QString m_writeBuffer;
  QString m_readBuffer;
  bool m_darkMode = false;
  QString m_language = QStringLiteral("en");
};

#endif // APPCONFIG_H
