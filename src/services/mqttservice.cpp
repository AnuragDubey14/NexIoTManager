#include "mqttservice.h"
#include <QFile>
#include <QSslCertificate>
#include <QSslKey>

MqttService::MqttService(QObject *parent)
    : QObject(parent)
{
    connect(&m_client, &QMqttClient::connected,
            this, &MqttService::connectionChanged);

    connect(&m_client, &QMqttClient::disconnected,
            this, &MqttService::connectionChanged);

    connect(&m_client, &QMqttClient::messageReceived,
            this, [this](const QByteArray &payload, const QMqttTopicName &topic) {
                emit messageReceived(topic.name(), QString::fromUtf8(payload));
            });

    connect(&m_client, &QMqttClient::errorChanged,
            this, [this](QMqttClient::ClientError error) {
                QString msg;
                switch (error) {
                case QMqttClient::NoError:
                    return;
                case QMqttClient::InvalidProtocolVersion:
                    msg = "Invalid MQTT protocol version.";
                    break;
                case QMqttClient::IdRejected:
                    msg = "Client ID was rejected by the broker.";
                    break;
                case QMqttClient::ServerUnavailable:
                    msg = "Broker server is unavailable.";
                    break;
                case QMqttClient::BadUsernameOrPassword:
                    msg = "Bad username or password.";
                    break;
                case QMqttClient::NotAuthorized:
                    msg = "Client is not authorized to connect.";
                    break;
                case QMqttClient::TransportInvalid:
                    msg = "Network transport error (check host/port/TLS).";
                    break;
                case QMqttClient::ProtocolViolation:
                    msg = "MQTT protocol violation.";
                    break;
                case QMqttClient::UnknownError:
                default:
                    msg = QString("Unknown MQTT error (%1).").arg(static_cast<int>(error));
                    break;
                }
                emit mqttError(msg);
            });
}

bool MqttService::connected() const
{
    return m_client.state() == QMqttClient::Connected;
}

bool MqttService::buildSslConfiguration(const MqttConfig &config,
                                        QSslConfiguration &sslConfig,
                                        QString &errorOut) const
{
    sslConfig = QSslConfiguration::defaultConfiguration();

    // 1. Choose TLS protocol version (1.2 or 1.3)
    if (config.tlsVersion == "TLS 1.2")
        sslConfig.setProtocol(QSsl::TlsV1_2);
    else
        sslConfig.setProtocol(QSsl::TlsV1_3);

    // 2. Load CA certificate if provided (used to verify the broker)
    if (!config.caCertPath.isEmpty()) {
        QFile caFile(config.caCertPath);
        if (!caFile.open(QIODevice::ReadOnly)) {
            errorOut = "Could not open CA certificate: " + config.caCertPath;
            return false;
        }
        const auto caCerts = QSslCertificate::fromDevice(&caFile, QSsl::Pem);
        if (caCerts.isEmpty()) {
            errorOut = "No valid PEM certificate found in CA file.";
            return false;
        }
        sslConfig.setCaCertificates(caCerts);
    }

    // 3. Load Client Certificate + Private Key (for Mutual TLS)
    if (config.certMode.contains("Mutual", Qt::CaseInsensitive) &&
        !config.clientCertPath.isEmpty() && !config.clientKeyPath.isEmpty()) {

        QFile certFile(config.clientCertPath);
        QFile keyFile(config.clientKeyPath);
        if (!certFile.open(QIODevice::ReadOnly) || !keyFile.open(QIODevice::ReadOnly)) {
            errorOut = "Could not open client certificate or private key file.";
            return false;
        }

        const auto clientCerts = QSslCertificate::fromDevice(&certFile, QSsl::Pem);
        QSslKey privateKey(&keyFile,
                           QSsl::Rsa,
                           QSsl::Pem,
                           QSsl::PrivateKey,
                           config.keyPassphrase.toUtf8());

        if (clientCerts.isEmpty() || privateKey.isNull()) {
            errorOut = "Invalid client certificate or private key (check passphrase).";
            return false;
        }

        sslConfig.setLocalCertificateChain(clientCerts);
        sslConfig.setPrivateKey(privateKey);
    }

    // 4. Optional bypass for self-signed certs during local testing
    if (config.allowSelfSigned) {
        sslConfig.setPeerVerifyMode(QSslSocket::VerifyNone);
    }

    return true;
}

void MqttService::connectWithConfig(const MqttConfig &config)
{
    // Basic broker settings
    m_client.setHostname(config.host);
    m_client.setPort(config.port);
    m_client.setClientId(config.clientId);
    m_client.setKeepAlive(config.keepAlive);
    m_client.setCleanSession(config.cleanSession);
    m_client.setProtocolVersion(config.mqttVersion == "5.0"
                                    ? QMqttClient::MQTT_5_0
                                    : QMqttClient::MQTT_3_1_1);

    // Last Will & Testament (LWT)
    if (config.willEnabled && !config.willTopic.isEmpty()) {
        m_client.setWillTopic(config.willTopic);
        m_client.setWillMessage(config.willPayload.toUtf8());
        m_client.setWillQoS(static_cast<quint8>(config.willQos));
        m_client.setWillRetain(config.willRetain);
    } else {
        m_client.setWillTopic(QString());
    }

    // Apply the chosen Security Level
    switch (config.securityLevel) {
    case SecurityLevel::None:
        // Level 1: No auth, plain TCP
        m_client.setUsername(QString());
        m_client.setPassword(QString());
        m_client.connectToHost();
        break;

    case SecurityLevel::UsernamePassword:
        // Level 2: Broker login, plain TCP
        m_client.setUsername(config.username);
        m_client.setPassword(config.password);
        m_client.connectToHost();
        break;

    case SecurityLevel::TlsCertificates: {
        // Level 3: Encrypted TLS (with optional username/password too)
        m_client.setUsername(config.username);
        m_client.setPassword(config.password);

        QSslConfiguration sslConfig;
        QString errorOut;
        if (!buildSslConfiguration(config, sslConfig, errorOut)) {
            emit mqttError(errorOut);
            return;
        }
        m_client.connectToHostEncrypted(sslConfig);
        break;
    }
    }
}

void MqttService::connectBroker(const QString &host, int port)
{
    MqttConfig quickConfig;
    quickConfig.host = host;
    quickConfig.port = static_cast<quint16>(port);
    quickConfig.securityLevel = SecurityLevel::None;
    connectWithConfig(quickConfig);
}

void MqttService::disconnectBroker()
{
    m_client.disconnectFromHost();
}

void MqttService::subscribeTopic(const QString &topic, int qos)
{
    if (connected() && !topic.isEmpty())
        m_client.subscribe(topic, static_cast<quint8>(qos));
}

void MqttService::publishMessage(const QString &topic,
                                 const QString &message,
                                 int qos,
                                 bool retain)
{
    if (connected() && !topic.isEmpty()) {
        m_client.publish(topic, message.toUtf8(), static_cast<quint8>(qos), retain);
    }
}