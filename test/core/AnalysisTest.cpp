#include <gtest/gtest.h>
#include <atomic>
#include <thread>
#include "Analysis.hpp"
#include "Reader.hpp"
#include "TestHelpers.hpp"

using namespace analysis;
using namespace std::chrono_literals;
using testutil::sample;
using testutil::t0;

namespace {
SensorConfig sensor(const std::string& id) {
    SensorConfig c;
    c.key = {"D", id};
    c.min = 0.0;
    c.max = 10.0;
    c.threshold = ThresholdKind::Fixed;
    return c;
}
}

TEST(AnalysisTest, UnknownSensorIsIgnored) {
    Analysis a;
    a.process(sample("D", "X", 5.0));
    EXPECT_TRUE(a.snapshot().empty());
}

TEST(AnalysisTest, EventsReachListener) {
    Analysis a;
    a.configureSensor(sensor("A"));
    std::vector<Event> received;
    a.setEventListener([&](const Event& e) { received.push_back(e); });

    a.process(sample("D", "A", 5.0));
    a.process(sample("D", "A", 20.0));
    ASSERT_EQ(received.size(), 2u);
    EXPECT_EQ(received[1].to, SensorState::Critical);
}

TEST(AnalysisTest, SessionEndsOnAbort) {
    Analysis a;
    a.configureSensor(sensor("A"));
    SessionConfig c;
    c.device_id = "D";
    c.operator_name = "Mario Rossi";
    c.abort.push_back({{"D", "A"}, -5.0, 15.0});
    ASSERT_TRUE(a.startSession(c, t0()));
    EXPECT_FALSE(a.startSession(c, t0()));   // una sola sessione per device

    a.process(sample("D", "A", 5.0, t0() + 1s));
    a.process(sample("D", "A", 20.0, t0() + 2s));

    EXPECT_FALSE(a.hasSession("D"));
    const auto done = a.takeFinishedSessions();
    ASSERT_EQ(done.size(), 1u);
    EXPECT_EQ(done[0].outcome, Outcome::Fail);
    EXPECT_EQ(done[0].packets, 2u);
}

TEST(AnalysisTest, ManualStop) {
    Analysis a;
    a.configureSensor(sensor("A"));
    SessionConfig c;
    c.device_id = "D";
    a.startSession(c, t0());
    const auto r = a.stopSession("D", t0() + 10s);
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(r->reason, "Stopped by operator");
    EXPECT_EQ(r->outcome, Outcome::Inconclusive);   // nessun campione
}

TEST(AnalysisTest, DeviceOfflineSetsSensorsOffline) {
    Analysis a;
    a.configureSensor(sensor("A"));
    a.process(sample("D", "A", 5.0));

    DeviceStatus st;
    st.device_id = "D";
    st.timestamp = t0();
    st.s = device_status::OFFLINE;
    a.update(st);

    EXPECT_FALSE(a.isDeviceOnline("D"));
    ASSERT_EQ(a.snapshot().size(), 1u);
    EXPECT_EQ(a.snapshot()[0].state, SensorState::Offline);
}

TEST(ReaderTest, ConsumesBufferUntilClosed) {
    testutil::SimpleQueue<SampleVariant<double>> queue;
    Analysis a;
    a.configureSensor(sensor("A"));
    std::atomic<int> events{0};
    a.setEventListener([&](const Event&) { ++events; });

    Reader reader(queue, a);
    reader.start();
    queue.try_push(sample("D", "A", 5.0));
    queue.try_push(sample("D", "A", 20.0));

    DeviceStatus st;
    st.device_id = "D";
    st.timestamp = t0();
    st.s = device_status::OFFLINE;
    queue.try_push(st);

    for (int i = 0; i < 100 && events.load() < 3; ++i)
        std::this_thread::sleep_for(10ms);
    reader.stop();

    EXPECT_EQ(events.load(), 3);                    // OK, CRITICAL, OFFLINE
    EXPECT_EQ(reader.takeSamples().size(), 2u);     // solo i Sample, non i DeviceStatus
    EXPECT_FALSE(queue.try_push(sample("D", "A", 1.0)));   // buffer chiuso
}
