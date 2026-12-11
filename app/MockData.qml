pragma Singleton
import QtQuick

QtObject {
    id: root

    //"WARNING" se il valore è entro il 10% del range da un limite
    readonly property real warningMargin: 0.10

    // deviceId -> sessione in corso
    property var sessions: ({})

    // contatore di cambiamenti della struttura ( sensori aggiunti, modificati o rimossi)
    property int structureVersion: 0

    signal sessionEnded(var session)
    signal ticked

    function startSession(config) {
        const s = {
            config: config,
            elapsedSec: 0,
            packets: 0,
            packetsPerSensor: {},
            lastPacketSec: {},
            lastDevicePacketSec: 0,
            samples: 0,
            outOfLimit: 0
        };
        const copy = Object.assign({}, sessions);
        copy[config.deviceId] = s;
        sessions = copy;
    }

    function stopSession(deviceId, reason, forcedOutcome) {
        const s = sessions[deviceId];
        if (!s)
            return;
        s.reason = reason;
        // Regola provvisoria, finché non faccio Outcome
        s.outcome = forcedOutcome ? forcedOutcome : s.samples < 10 ? "INCONCLUSIVE" : (s.outOfLimit / s.samples <= 0.05 ? "PASS" : "FAIL");
        const copy = Object.assign({}, sessions);
        delete copy[deviceId];
        sessions = copy;
        sessionEnded(s);
    }

    function updateSession(device) {
        const s = sessions[device.deviceId];
        if (!s)
            return;
        const t = s.config.termination;
        const id = device.deviceId;
        const sensors = device.sensors;
        s.elapsedSec += 1;

        // conteggi e soglie di arresto
        let devicePacket = false;
        for (let j = 0; j < sensors.count; ++j) {
            const x = sensors.get(j);
            if (!x.online)
                continue;
            devicePacket = true;
            s.packets++;
            s.packetsPerSensor[x.sensorId] = (s.packetsPerSensor[x.sensorId] || 0) + 1;
            s.lastPacketSec[x.sensorId] = s.elapsedSec;
            s.samples++;
            if (x.status === "critical")
                s.outOfLimit++;
            for (const a of t.abortThresholds)
                if (a.sensorId === x.sensorId && (x.value < a.min || x.value > a.max))
                    return stopSession(id, "Abort threshold reached on " + x.sensorId, "FAIL");
        }
        if (devicePacket)
            s.lastDevicePacketSec = s.elapsedSec;

        // tempo
        if (t.durationMin !== null && s.elapsedSec >= t.durationMin * 60)
            return stopSession(id, "Time limit reached");

        // pacchetti
        if (t.packetCount !== null) {
            if (t.packetScope === "device" && s.packets >= t.packetCount)
                return stopSession(id, "Packet count reached");
            if (t.packetScope === "sensor") {
                let all = true;
                for (let j = 0; j < sensors.count; ++j)
                    if ((s.packetsPerSensor[sensors.get(j).sensorId] || 0) < t.packetCount) {
                        all = false;
                        break;
                    }
                if (all)
                    return stopSession(id, "Packet count reached on every sensor");
            }
        }

        // gap tra pacchetti
        if (t.maxGapSec !== null) {
            if (t.gapScope === "device" && s.elapsedSec - s.lastDevicePacketSec > t.maxGapSec)
                return stopSession(id, "No packets from the device for more than " + t.maxGapSec + " s", "INCONCLUSIVE");
            if (t.gapScope === "sensor")
                for (let j = 0; j < sensors.count; ++j) {
                    const sid = sensors.get(j).sensorId;
                    if (s.elapsedSec - (s.lastPacketSec[sid] || 0) > t.maxGapSec)
                        return stopSession(id, "No packets from " + sid + " for more than " + t.maxGapSec + " s", "INCONCLUSIVE");
                }
        }

        // notifica l'interfaccia (nuovi oggetti = binding aggiornati)
        const copy = Object.assign({}, sessions);
        copy[id] = Object.assign({}, s);
        sessions = copy;
    }

    function findDevice(deviceId) {
        for (let i = 0; i < devices.count; ++i)
            if (devices.get(i).deviceId === deviceId)
                return i;
        return -1;
    }

    function findSensor(deviceIndex, sensorId) {
        const sensors = devices.get(deviceIndex).sensors;
        for (let i = 0; i < sensors.count; ++i)
            if (sensors.get(i).sensorId === sensorId)
                return i;
        return -1;
    }

    function addDevice(data) {
        devices.append({
            deviceId: data.deviceId,
            name: data.name,
            serial: data.serial,
            description: data.description,
            revision: data.revision,
            status: "offline",
            sensors: []
        });
        // qui la versione vera chiederà il subscribe al modulo di acquisizione
        console.log("Subscribe request: aeromonitor/" + data.deviceId + "/#");
        structureVersion++;
        return devices.count - 1;
    }

    function updateDevice(index, data) {
        devices.setProperty(index, "name", data.name);
        devices.setProperty(index, "serial", data.serial);
        devices.setProperty(index, "description", data.description);
        devices.setProperty(index, "revision", data.revision);
        structureVersion++;
    }

    function addSensor(deviceIndex, data) {
        devices.get(deviceIndex).sensors.append({
            sensorId: data.sensorId,
            quantity: data.quantity,
            unit: data.unit,
            minLimit: data.minLimit,
            maxLimit: data.maxLimit,
            value: (data.minLimit + data.maxLimit) / 2,
            online: true,
            status: "ok"
        });
        structureVersion++;
    }

    function updateSensor(deviceIndex, sensorIndex, data) {
        const sensors = devices.get(deviceIndex).sensors;
        sensors.setProperty(sensorIndex, "quantity", data.quantity);
        sensors.setProperty(sensorIndex, "unit", data.unit);
        sensors.setProperty(sensorIndex, "minLimit", data.minLimit);
        sensors.setProperty(sensorIndex, "maxLimit", data.maxLimit);
        structureVersion++;
    }

    function removeSensor(deviceIndex, sensorIndex) {
        devices.get(deviceIndex).sensors.remove(sensorIndex);
        structureVersion++;
    }

    property ListModel devices: ListModel {
        ListElement {
            deviceId: "DJ-01"
            name: "Drone DJ-01"
            serial: "J1111111111"
            description: "Civil test drone"
            revision: "Rev. A"
            status: "ok"
            sensors: [
                ListElement {
                    sensorId: "TEMP-M1"
                    quantity: "Temperature"
                    unit: "°C"
                    minLimit: 0
                    maxLimit: 26
                    value: 11
                    online: true
                    status: "ok"
                },
                ListElement {
                    sensorId: "VOLT-B1"
                    quantity: "Voltage"
                    unit: "V"
                    minLimit: 10
                    maxLimit: 12.6
                    value: 11.8
                    online: false
                    status: "offline"
                },
                ListElement {
                    sensorId: "ALT-01"
                    quantity: "Altitude"
                    unit: "m"
                    minLimit: 0
                    maxLimit: 200
                    value: 140
                    online: true
                    status: "ok"
                }
            ]
        }
        ListElement {
            deviceId: "B2"
            name: "Engine bench B2"
            serial: "B2000000002"
            description: "Engine test bench"
            revision: "Rev. C"
            status: "ok"
            sensors: [
                ListElement {
                    sensorId: "TEMP-E1"
                    quantity: "Temperature"
                    unit: "°C"
                    minLimit: 20
                    maxLimit: 90
                    value: 84
                    online: true
                    status: "ok"
                },
                ListElement {
                    sensorId: "VIB-01"
                    quantity: "Vibration"
                    unit: "mm/s"
                    minLimit: 0
                    maxLimit: 10
                    value: 4
                    online: true
                    status: "ok"
                }
            ]
        }
        ListElement {
            deviceId: "R-7"
            name: "Robot R-7"
            serial: "R7000000007"
            description: "Industrial robot arm"
            revision: "Rev. B"
            status: "ok"
            sensors: [
                ListElement {
                    sensorId: "CURR-J1"
                    quantity: "Current"
                    unit: "A"
                    minLimit: 0
                    maxLimit: 5
                    value: 5.4
                    online: true
                    status: "ok"
                }
            ]
        }
        ListElement {
            deviceId: "EL-3"
            name: "Electronic unit EL-3"
            serial: "E3000000003"
            description: "Electronic equipment"
            revision: "Rev. A"
            status: "ok"
            sensors: [
                ListElement {
                    sensorId: "TEMP-B1"
                    quantity: "Temperature"
                    unit: "°C"
                    minLimit: 0
                    maxLimit: 70
                    value: 35
                    online: false
                    status: "offline"
                }
            ]
        }
    }

    property Timer ticker: Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: root.tick()
    }

    function sensorStatus(value, min, max, online) {
        if (!online)
            return "offline";
        if (value < min || value > max)
            return "critical";
        const margin = (max - min) * warningMargin;
        if (value < min + margin || value > max - margin)
            return "warning";
        return "ok";
    }

    function tick() {
        const rank = {
            ok: 0,
            warning: 1,
            critical: 2
        };
        for (let i = 0; i < devices.count; ++i) {
            const sensors = devices.get(i).sensors;
            let worst = "ok";
            let anyOnline = false;
            for (let j = 0; j < sensors.count; ++j) {
                const s = sensors.get(j);
                if (s.online) {
                    anyOnline = true;
                    const range = s.maxLimit - s.minLimit;
                    let v = s.value + (Math.random() - 0.5) * range * 0.05;
                    v = Math.max(s.minLimit - range * 0.2, Math.min(s.maxLimit + range * 0.2, v));
                    sensors.setProperty(j, "value", Math.round(v * 10) / 10);
                }
                const st = sensorStatus(sensors.get(j).value, s.minLimit, s.maxLimit, s.online);
                sensors.setProperty(j, "status", st);
                if (st !== "offline" && rank[st] > rank[worst])
                    worst = st;
            }
            devices.setProperty(i, "status", anyOnline ? worst : "offline");
            updateSession(devices.get(i));
        }
        ticked();
    }

    function statusColor(st) {
        return st === "ok" ? "#2e7d32" : st === "warning" ? "#f9a825" : st === "critical" ? "#c62828" : "#9e9e9e";
    }

    function statusLabel(st) {
        return st.toUpperCase();
    }
}
