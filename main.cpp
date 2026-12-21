#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>

#include "src/services/mqttservice.h"
#include "src/model/MqttConfig.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    MqttService mqttService;

    // 1. Log connection state changes and errors to Qt Creator's Application Output
    QObject::connect(&mqttService, &MqttService::connectionChanged, [&mqttService]() {
        qDebug() << "MQTT connected:" << mqttService.connected();
    });

    QObject::connect(&mqttService, &MqttService::mqttError, [](const QString &err) {
        qDebug() << "MQTT ERROR:" << err;
    });

    engine.rootContext()->setContextProperty(
        "mqttService",
        &mqttService
        );

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() {
            QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection
        );

    engine.loadFromModule("NexIoTManager", "Main");

    // AWS IoT Core TLS connection test
    MqttConfig cfg;
    cfg.host = "a16akhekx80vph-ats.iot.ap-south-1.amazonaws.com";
    cfg.port = 8883;
    cfg.securityLevel = SecurityLevel::TlsCertificates;
    cfg.tlsVersion = "TLS 1.2"; // AWS IoT Core supports TLS 1.2 (and 1.3 in newer regions)
    cfg.certMode = "Mutual TLS (client cert)";

    // Use forward slashes (/) on Windows!
    cfg.caCertPath     = "C:/Users/Anurag/Downloads/Certs/AmazonRootCA1 (3).pem";
    cfg.clientCertPath = "C:/Users/Anurag/Downloads/Certs/d8e0e93616a0c32ae50602ad99c1b566dbef0cb24d7b898a8897683224d9f6d1-certificate.pem.crt";
    cfg.clientKeyPath  = "C:/Users/Anurag/Downloads/Certs/d8e0e93616a0c32ae50602ad99c1b566dbef0cb24d7b898a8897683224d9f6d1-private.pem.key";

    cfg.username = "";          // Not needed for standard AWS IoT Mutual TLS
    cfg.password = "";          // Not needed for standard AWS IoT Mutual TLS
    cfg.keyPassphrase = "";     // AWS IoT private keys are unencrypted by default
    cfg.allowSelfSigned = false;
    cfg.clientId = "GridIoT-PC-1000";


    mqttService.connectWithConfig(cfg);

    // 1. Wait until connected, then subscribe to your topic
    QObject::connect(&mqttService, &MqttService::connectionChanged, [&mqttService]() {
        qDebug() << "MQTT connected:" << mqttService.connected();

        if (mqttService.connected()) {
            // Subscribe once the TLS handshake is completely finished
            const QString topic = "tusmart/maint/tpddl/grid/10/data"; // Replace with your AWS IoT topic
            const int qos = 1;                               // 0, 1, or 2
            mqttService.subscribeTopic(topic, qos);
            qDebug() << "Subscribed to:" << topic << "(QoS" << qos << ")";
        }
    });

    // 2. Listen for incoming messages on subscribed topics
    QObject::connect(&mqttService, &MqttService::messageReceived,
                     [](const QString &topic, const QString &message) {
                         qDebug() << "MESSAGE RECEIVED | Topic:" << topic << "| Payload:" << message;
                     });

    // 3. Log any MQTT/TLS errors
    QObject::connect(&mqttService, &MqttService::mqttError, [](const QString &err) {
        qDebug() << "MQTT ERROR:" << err;
    });
    return app.exec();
}