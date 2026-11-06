#include "Config.h"
#include <QDir>
#include <QSettings>

Config::Config(QObject* parent) : QObject(parent) {
    QString userDir = QDir::homePath();
    QString path = userDir + "/sino_timesync.ini";
    QSettings s(path, QSettings::IniFormat);

    m_vid = s.value("vid", "0x258A").toString();
    m_pid = s.value("pid", "0x0138").toString();
    m_writeBuffer = s.value("write_buffer", "").toString();
    m_readBuffer = s.value("read_buffer", "").toString();
}

QString Config::vid() const {
    return m_vid;
}

void Config::setVid(const QString& v) {
    if (m_vid != v) {
        m_vid = v;
        emit changed();
    }
}

QString Config::pid() const {
    return m_pid;
}

void Config::setPid(const QString& v) {
    if (m_pid != v) {
        m_pid = v;
        emit changed();
    }
}

QString Config::write_buffer() const {
    return m_writeBuffer;
}

void Config::setWriteBuffer(const QString& v) {
    if (m_writeBuffer != v) {
        m_writeBuffer = v;
        emit changed();
    }
}

QString Config::read_buffer() const {
    return m_readBuffer;
}

void Config::setReadBuffer(const QString& v) {
    if (m_readBuffer != v) {
        m_readBuffer = v;
        emit changed();
    }
}

void Config::save() {
    QString userDir = QDir::homePath();
    QString path = userDir + "/sino_timesync.ini";
    QSettings s(path, QSettings::IniFormat);

    s.setValue("vid", m_vid);
    s.setValue("pid", m_pid);
    s.setValue("write_buffer", m_writeBuffer);  //修复原代码笔误：去掉逗号
    s.setValue("read_buffer", m_readBuffer);    //新增read_buffer持久化

    s.sync();
}
