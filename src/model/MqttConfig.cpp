#include "MqttConfig.h"

// ---- SubscriptionItem ----

QJsonObject SubscriptionItem::toJson() const
{
    return {
        {"topicFilter", topicFilter},
        {"qos", qos},
        {"paused", paused}
    };
}

SubscriptionItem SubscriptionItem::fromJson(const QJsonObject &obj)
{
    SubscriptionItem item;
    item.topicFilter = obj.value("topicFilter").toString();
    item.qos = obj.value("qos").toInt(1);
    item.paused = obj.value("paused").toBool(false);
    return item;
}

// ---- CommandPreset ----

QJsonObject CommandPreset::toJson() const
{
    return {
        {"name", name},
        {"topic", topic},
        {"qos", qos},
        {"retain", retain},
        {"payloadFormat", payloadFormat},
        {"payload", payload}
    };
}

CommandPreset CommandPreset::fromJson(const QJsonObject &obj)
{
    CommandPreset preset;
    preset.name = obj.value("name").toString();
    preset.topic = obj.value("topic").toString();
    preset.qos = obj.value("qos").toInt(1);
    preset.retain = obj.value("retain").toBool(false);
    preset.payloadFormat = obj.value("payloadFormat").toString("JSON");
    preset.payload = obj.value("payload").toString();
    return preset;
}

// ---- MqttConfig ----

QJsonObject MqttConfig::toJson() const
{
    QJsonArray subsArray;
    for (const auto &sub : subscriptions)
        subsArray.append(sub.toJson());

    QJsonArray presetsArray;
    for (const auto &preset : presets)
        presetsArray.append(preset.toJson());

    return {
        {"name", name},
        {"protocol", protocol},
        {"host", host},
        {"port", static_cast<int>(port)},
        {"clientId", clientId},
        {"mqttVersion", mqttVersion},
        {"keepAlive", static_cast<int>(keepAlive)},
        {"timeoutSeconds", timeoutSeconds},
        {"cleanSession", cleanSession},
        {"autoReconnect", autoReconnect},
        {"connectOnStart", connectOnStart},
        {"securityLevel", static_cast<int>(securityLevel)},
        {"username", username},
        {"password", rememberPassword ? password : QString()},
        {"rememberPassword", rememberPassword},
        {"tlsVersion", tlsVersion},
        {"certMode", certMode},
        {"caCertPath", caCertPath},
        {"clientCertPath", clientCertPath},
        {"clientKeyPath", clientKeyPath},
        {"keyPassphrase", keyPassphrase},
        {"verifyHostname", verifyHostname},
        {"allowSelfSigned", allowSelfSigned},
        {"willEnabled", willEnabled},
        {"willTopic", willTopic},
        {"willPayload", willPayload},
        {"willQos", willQos},
        {"willRetain", willRetain},
        {"resubscribeOnReconnect", resubscribeOnReconnect},
        {"subscriptions", subsArray},
        {"presets", presetsArray}
    };
}

MqttConfig MqttConfig::fromJson(const QJsonObject &obj)
{
    MqttConfig c;
    c.name = obj.value("name").toString("Unnamed");
    c.protocol = obj.value("protocol").toString("mqtt://");
    c.host = obj.value("host").toString("localhost");
    c.port = static_cast<quint16>(obj.value("port").toInt(1883));
    c.clientId = obj.value("clientId").toString("NexIoTDesktop");
    c.mqttVersion = obj.value("mqttVersion").toString("5.0");
    c.keepAlive = static_cast<quint16>(obj.value("keepAlive").toInt(60));
    c.timeoutSeconds = obj.value("timeoutSeconds").toInt(10);
    c.cleanSession = obj.value("cleanSession").toBool(true);
    c.autoReconnect = obj.value("autoReconnect").toBool(true);
    c.connectOnStart = obj.value("connectOnStart").toBool(false);
    c.securityLevel = static_cast<SecurityLevel>(obj.value("securityLevel").toInt(0));
    c.username = obj.value("username").toString();
    c.password = obj.value("password").toString();
    c.rememberPassword = obj.value("rememberPassword").toBool(false);
    c.tlsVersion = obj.value("tlsVersion").toString("TLS 1.3");
    c.certMode = obj.value("certMode").toString("Mutual TLS (client cert)");
    c.caCertPath = obj.value("caCertPath").toString();
    c.clientCertPath = obj.value("clientCertPath").toString();
    c.clientKeyPath = obj.value("clientKeyPath").toString();
    c.keyPassphrase = obj.value("keyPassphrase").toString();
    c.verifyHostname = obj.value("verifyHostname").toBool(true);
    c.allowSelfSigned = obj.value("allowSelfSigned").toBool(false);
    c.willEnabled = obj.value("willEnabled").toBool(false);
    c.willTopic = obj.value("willTopic").toString("devices/nexiot/status");
    c.willPayload = obj.value("willPayload").toString("offline");
    c.willQos = obj.value("willQos").toInt(1);
    c.willRetain = obj.value("willRetain").toBool(true);
    c.resubscribeOnReconnect = obj.value("resubscribeOnReconnect").toBool(true);

    for (const auto &v : obj.value("subscriptions").toArray())
        c.subscriptions.append(SubscriptionItem::fromJson(v.toObject()));

    for (const auto &v : obj.value("presets").toArray())
        c.presets.append(CommandPreset::fromJson(v.toObject()));

    return c;
}

MqttConfig MqttConfig::defaultLocal()
{
    MqttConfig c;
    c.name = "Local Mosquitto";
    c.host = "localhost";
    c.port = 1883;
    c.securityLevel = SecurityLevel::None;
    return c;
}