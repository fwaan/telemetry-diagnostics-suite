#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QIcon>
#include <QTimer>
#include <QtQml>
#include <chrono>
#include "Analysis.hpp"
#include "Reader.hpp"
#include "SensorListModel.hpp"
#include "fakes/FakeDataSource.hpp"
#include "fakes/InMemoryQueue.hpp"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/qt/qml/app/appicon.png"));
    QQuickStyle::setStyle("Basic");

    // the buffer between the network part and the analysis
    // TEMPORARY: InMemoryQueue until the real queue of the network part is merged, to remove once fully connected
    InMemoryQueue<SampleVariant<double>> buffer(10000);

    // analysis side: the Reader takes from the buffer and feeds the analysis in its own thread
    analysis::Analysis analysis;
    analysis::Reader reader(buffer, analysis);

    // TEMPORARY: sensors configured by hand, later they will come from the device catalog, to remove once fully connected
    const std::vector<FakeDataSource::FakeSensor> fakeSensors = {
        {{"DJ-01", "TEMP-M1"}, 0.0, 26.0},
        {{"DJ-01", "ALT-01"}, 0.0, 200.0},
        };
    for (const auto& s : fakeSensors) {
        analysis::SensorConfig c;
        c.key = s.key;
        c.min = s.min;
        c.max = s.max;
        c.threshold = analysis::ThresholdKind::Fixed;
        analysis.configureSensor(c);
    }

    // data producer
    // TEMPORARY: FakeDataSource does what the Ingress will do (push into the buffer from another thread), to remove once fully connected
    FakeDataSource source(buffer, fakeSensors);

    // adapters for QML
    SensorListModel sensorModel(analysis);
    qmlRegisterSingletonInstance("app.backend", 1, 0, "SensorModel", &sensorModel);

    // every second: time based checks (STALE, sessions) and GUI update, both in the GUI thread
    QTimer ticker;
    QObject::connect(&ticker, &QTimer::timeout, [&] {
        analysis.tick(std::chrono::system_clock::now());
        sensorModel.refresh();
    });

    reader.start();
    source.start();
    source.setDeviceOnline("DJ-01", true);
    // this is used to test the stale part will make the device offline after a bit, to remove once fully connected
    QTimer::singleShot(5000, [&] { source.setDeviceOnline("DJ-01", false); });
    ticker.start(1000);
    sensorModel.refresh();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    engine.loadFromModule("app", "Main");
    const int result = app.exec();

    // stop the threads in order: first the producer, then the reader (it closes the buffer)
    source.stop();
    reader.stop();
    return result;
}