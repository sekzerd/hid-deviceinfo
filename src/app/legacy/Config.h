#ifndef CONFIG_H
#define CONFIG_H

#include <QObject>
#include <QString>

class Config : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString vid READ vid WRITE setVid NOTIFY changed)
    Q_PROPERTY(QString pid READ pid WRITE setPid NOTIFY changed)
    Q_PROPERTY(QString write_buffer READ write_buffer WRITE setWriteBuffer NOTIFY changed)
    Q_PROPERTY(QString read_buffer READ read_buffer WRITE setReadBuffer NOTIFY changed)

public:
    explicit Config(QObject* parent = nullptr);

    QString vid() const;
    void setVid(const QString& v);

    QString pid() const;
    void setPid(const QString& v);

    QString write_buffer() const;
    void setWriteBuffer(const QString& v);

    QString read_buffer() const;
    void setReadBuffer(const QString& v);

    Q_INVOKABLE void save();

signals:
    void changed();

private:
    QString m_vid;
    QString m_pid;
    QString m_writeBuffer;
    QString m_readBuffer;
};

#endif  // CONFIG_H
