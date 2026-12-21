#ifndef MQTTSERVICE_H
#define MQTTSERVICE_H

#include <QObject>
#include <QMqttClient>
#include <QSslConfiguration>
#include "../model/MqttConfig.h"

class MqttService : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool connected
                   READ connected
                       NOTIFY connectionChanged)

public:
    explicit MqttService(QObject *parent = nullptr);

    bool connected() const;

    // Connects using a full MqttConfig (supports all 3 security levels + LWT)
    void connectWithConfig(const MqttConfig &config);

    // Simple helper kept for quick testing from QML
    Q_INVOKABLE void connectBroker(const QString &host, int port);

    Q_INVOKABLE void disconnectBroker();

    Q_INVOKABLE void subscribeTopic(const QString &topic, int qos = 1);

    Q_INVOKABLE void publishMessage(const QString &topic,
                                    const QString &message,
                                    int qos = 1,
                                    bool retain = false);

signals:
    void connectionChanged();
    void messageReceived(const QString &topic, const QString &message);
    void mqttError(const QString &error);

private:
    // Helper function that reads .crt/.pem/.key files for Security Level 3
    bool buildSslConfiguration(const MqttConfig &config,
                               QSslConfiguration &sslConfig,
                               QString &errorOut) const;

    QMqttClient m_client;
};

#endif // MQTTSERVICE_H