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
#include "catalog/DeviceCatalog.hpp"
#include "fakes/FakeDataSource.hpp"
#include "fakes/InMemoryDeviceCatalog.hpp"
#include "fakes/InMemoryQueue.hpp"

namespace {
// configures the analysis with every sensor of the catalog, limits taken from the registry data
void configureAnalysis(analysis::Analysis& analysis, const DeviceCatalog& catalog) {
    for (const auto& device : catalog.devices()) {
        for (const auto& sensor : device.sensors) {
            analysis::SensorConfig c;
            c.key = {device.device_id, sensor.sensor_id};
            c.min = sensor.min_limit;
            c.max = sensor.max_limit;
            // default threshold is Margin 10%, so WARNING near the limits like in MockData
            analysis.configureSensor(c);
        }
    }
}

// TEMPORARY: the fake producer generates data for every sensor of the catalog, to remove once fully connected
std::vector<FakeDataSource::FakeSensor> fakeSensorsFrom(const DeviceCatalog& catalog) {
    std::vector<FakeDataSource::FakeSensor> result;
    for (const auto& device : catalog.devices())
        for (const auto& sensor : device.sensors)
            result.push_back({{device.device_id, sensor.sensor_id}, sensor.min_limit, sensor.max_limit});
    return result;
}
}

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/qt/qml/app/appicon.png"));
    QQuickStyle::setStyle("Basic");

    // registry data seen by the GUI
    // TEMPORARY: InMemoryDeviceCatalog until the adapter over the device registry is ready, to remove once fully connected
    InMemoryDeviceCatalog catalog;
    catalog.loadExampleDevices();

    // the buffer between the network part and the analysis
    // TEMPORARY: InMemoryQueue until the real queue of the network part is merged, to remove once fully connected
    InMemoryQueue<SampleVariant<double>> buffer(10000);

    // analysis side: the analysis is configured from the catalog, the Reader takes from the buffer and feeds the analysis in its own thread
    analysis::Analysis analysis;
    configureAnalysis(analysis, catalog);
    analysis::Reader reader(buffer, analysis);

    // data producer
    // TEMPORARY: FakeDataSource does what the Ingress will do (push into the buffer from another thread), to remove once fully connected
    FakeDataSource source(buffer, fakeSensorsFrom(catalog));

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
    // TEMPORARY: every device online except EL-3, so its sensor is shown as STALE, to remove once fully connected
    for (const auto& device : catalog.devices())
        source.setDeviceOnline(device.device_id, device.device_id != "EL-3");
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