#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QIcon>
#include <QTimer>
#include <QtQml>
#include <chrono>
#include <random>
#include "Analysis.hpp"
#include "SensorListModel.hpp"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/qt/qml/app/appicon.png"));
    QQuickStyle::setStyle("Basic");

    // C++ side: the analysis and its adapter for QML
    analysis::Analysis analysis;
    SensorListModel sensorModel(analysis);

    // TEMPORARY: two sensors and random samples, until the network part is connected
    for (const auto& [id, min, max] : {std::tuple{"TEMP-M1", 0.0, 26.0}, std::tuple{"ALT-01", 0.0, 200.0}}) {
        analysis::SensorConfig c;
        c.key = {"DJ-01", id};
        c.min = min;
        c.max = max;
        c.threshold = analysis::ThresholdKind::Fixed;
        analysis.configureSensor(c);
    }
    std::mt19937 rng{std::random_device{}()};
    QTimer fakeData;
    QObject::connect(&fakeData, &QTimer::timeout, [&] {
        const auto now = std::chrono::system_clock::now();
        std::uniform_real_distribution<double> temp(-2.0, 30.0), alt(0.0, 210.0);
        analysis.process(Sample<double>{{"DJ-01", "TEMP-M1"}, now, now, temp(rng)});
        analysis.process(Sample<double>{{"DJ-01", "ALT-01"}, now, now, alt(rng)});
    });
    fakeData.start(500);
    // END TEMPORARY #torectify

    // every second: time based checks (STALE, sessions) and GUI update, both in the GUI thread
    QTimer ticker;
    QObject::connect(&ticker, &QTimer::timeout, [&] {
        analysis.tick(std::chrono::system_clock::now());
        sensorModel.refresh();
    });
    ticker.start(1000);
    sensorModel.refresh();

    // the model is visible in QML as the singleton SensorModel of the module app.backend
    qmlRegisterSingletonInstance("app.backend", 1, 0, "SensorModel", &sensorModel);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    engine.loadFromModule("app", "Main");
    return app.exec();
}