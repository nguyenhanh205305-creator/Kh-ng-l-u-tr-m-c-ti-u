#include <JuceHeader.h>
#include <iostream>
#include <thread>
#include <atomic>
#include <mutex>
#include "AudioEngine.h"
#include "VSTHost.h"

static std::mutex outputMutex;

static void emitJson(const juce::var& value) {
    const std::lock_guard<std::mutex> lock(outputMutex);
    std::cout << juce::JSON::toString(value, true).toStdString() << std::endl;
}

static juce::var response(int id, bool ok, const juce::var& data = {}, const juce::String& error = {}) {
    auto* object = new juce::DynamicObject();
    object->setProperty("id", id);
    object->setProperty("ok", ok);
    if (ok) object->setProperty("data", data);
    else object->setProperty("error", error);
    return juce::var(object);
}

int main() {
    juce::ScopedJuceInitialiser_GUI initialiser;
    AudioEngine engine;
    VSTHost vstHost;

    const auto startError = engine.start();

    {
        auto* ready = new juce::DynamicObject();
        ready->setProperty("event", "ready");
        ready->setProperty("audioStarted", startError.isEmpty());
        ready->setProperty("audioError", startError);
        emitJson(juce::var(ready));
    }

    std::atomic<bool> running { true };

    std::thread meterThread([&] {
        while (running.load()) {
            auto* data = new juce::DynamicObject();
            data->setProperty("input", engine.getInputLevel());
            data->setProperty("left", engine.getLeftLevel());
            data->setProperty("right", engine.getRightLevel());
            data->setProperty("cpu", 0.0);

            auto* event = new juce::DynamicObject();
            event->setProperty("event", "meters");
            event->setProperty("data", juce::var(data));
            emitJson(juce::var(event));
            std::this_thread::sleep_for(std::chrono::milliseconds(80));
        }
    });

    std::string line;
    while (running.load() && std::getline(std::cin, line)) {
        auto parsed = juce::JSON::parse(juce::String::fromUTF8(line.c_str()));
        auto* object = parsed.getDynamicObject();
        if (object == nullptr) continue;

        const int id = static_cast<int>(object->getProperty("id"));
        const auto command = object->getProperty("command").toString();
        const auto payload = object->getProperty("payload");
        auto* p = payload.getDynamicObject();

        if (command == "shutdown") {
            running.store(false);
            emitJson(response(id, true));
        } else if (command == "setParameter" && p != nullptr) {
            const auto parameter = p->getProperty("parameter").toString();
            const float value = static_cast<float>(p->getProperty("value"));
            engine.dsp().setParameter(parameter, value);
            emitJson(response(id, true));
        } else if (command == "setBypass" && p != nullptr) {
            engine.dsp().setBypassed(
                p->getProperty("module").toString(),
                static_cast<bool>(p->getProperty("bypassed")));
            emitJson(response(id, true));
        } else if (command == "scanPlugins") {
            const auto names = vstHost.scanDefaultVST3Folders();
            juce::Array<juce::var> items;
            for (const auto& name : names) items.add(name);

            auto* data = new juce::DynamicObject();
            data->setProperty("plugins", juce::var(items));
            emitJson(response(id, true, juce::var(data)));
        } else if (command == "listAudioDevices") {
            emitJson(response(id, true, engine.listAudioDevices()));
        } else if (command == "getAudioSettings") {
            emitJson(response(id, true, engine.getAudioDeviceInfo()));
        } else if (command == "setAudioDevice" && p != nullptr) {
            const auto deviceType = p->getProperty("deviceType").toString();
            const auto inputDevice = p->getProperty("inputDevice").toString();
            const auto outputDevice = p->getProperty("outputDevice").toString();
            const double sampleRate = static_cast<double>(p->getProperty("sampleRate"));
            const int bufferSize = static_cast<int>(p->getProperty("bufferSize"));
            const auto err = engine.applyAudioDeviceSetup(deviceType, inputDevice, outputDevice, sampleRate, bufferSize);
            if (err.isEmpty()) emitJson(response(id, true));
            else emitJson(response(id, false, {}, err));
        } else if (command == "refreshDevices") {
            emitJson(response(id, true, engine.listAudioDevices()));
        } else if (command == "testAudio" && p != nullptr) {
            const auto action = p->getProperty("action").toString();
            if (action == "start") engine.startTestTone();
            else engine.stopTestTone();
            emitJson(response(id, true));
        } else {
            emitJson(response(id, false, {}, "Unknown command: " + command));
        }
    }

    running.store(false);
    if (meterThread.joinable()) meterThread.join();
    engine.stop();
    return 0;
}
