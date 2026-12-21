#ifndef MQTTCONFIG_H
#define MQTTCONFIG_H

#include <QString>
#include <QList>
#include <QJsonObject>
#include <QJsonArray>

// All three MQTT security levels from your design
enum class SecurityLevel {
    None = 0,               // Level 1: Plain TCP, no auth
    UsernamePassword = 1,   // Level 2: Broker login
    TlsCertificates = 2     // Level 3: Encrypted, CA + optional client cert
};

// Represents one saved subscription topic filter
struct SubscriptionItem {
    QString topicFilter;
    int qos = 1;
    bool paused = false;

    QJsonObject toJson() const;
    static SubscriptionItem fromJson(const QJsonObject &obj);
};

// Represents one saved publish command preset
struct CommandPreset {
    QString name;
    QString topic;
    int qos = 1;
    bool retain = false;
    QString payloadFormat = "JSON";
    QString payload;

    QJsonObject toJson() const;
    static CommandPreset fromJson(const QJsonObject &obj);
};

// Holds every setting for a single MQTT broker profile
struct MqttConfig {
    // Profile identity
    QString name = "Local Mosquitto";

    // Broker connection settings
    QString protocol = "mqtt://"; // "mqtt://" or "mqtts://"
    QString host = "localhost";
    quint16 port = 1883;
    QString clientId = "NexIoTDesktop";
    QString mqttVersion = "5.0";  // "3.1.1" or "5.0"
    quint16 keepAlive = 60;
    int timeoutSeconds = 10;
    bool cleanSession = true;
    bool autoReconnect = true;
    bool connectOnStart = false;

    // Security level
    SecurityLevel securityLevel = SecurityLevel::None;

    // Level 2: Username & Password
    QString username;
    QString password;
    bool rememberPassword = false;

    // Level 3: TLS / Certificates
    QString tlsVersion = "TLS 1.3"; // "TLS 1.2" or "TLS 1.3"
    QString certMode = "Mutual TLS (client cert)";
    QString caCertPath;
    QString clientCertPath;
    QString clientKeyPath;
    QString keyPassphrase;
    bool verifyHostname = true;
    bool allowSelfSigned = false;

    // Last Will & Testament (LWT)
    bool willEnabled = false;
    QString willTopic = "devices/nexiot/status";
    QString willPayload = "offline";
    int willQos = 1;
    bool willRetain = true;

    // Topics & Presets
    bool resubscribeOnReconnect = true;
    QList<SubscriptionItem> subscriptions;
    QList<CommandPreset> presets;

    // Serialization helpers for saving/loading JSON
    QJsonObject toJson() const;
    static MqttConfig fromJson(const QJsonObject &obj);

    // Helper to create a sensible default profile
    static MqttConfig defaultLocal();
};

#endif // MQTTCONFIG_H