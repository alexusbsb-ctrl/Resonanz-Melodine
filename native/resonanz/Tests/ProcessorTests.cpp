#include "PluginProcessor.h"
#include <iostream>
#include <stdexcept>
#include <limits>

void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
int main() {
    juce::ScopedJuceInitialiser_GUI initialise;
    for (double rate : {44100.0, 48000.0, 96000.0, 192000.0}) {
        for (int channelCount : {1, 2}) {
            ResonanzProcessor processor;
            auto layout = processor.getBusesLayout();
            layout.inputBuses.set(0, channelCount == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo());
            layout.outputBuses.set(0, layout.inputBuses[0]);
            require(processor.setBusesLayout(layout), "Mono/stereo layout must be accepted");
            processor.prepareToPlay(rate, 512);
            for (int mode : {0, 1, 2}) {
                processor.reset();
                auto* bypass = processor.parameters.getParameter("bypass");
                require(bypass != nullptr, "Bypass parameter must exist");
                bypass->setValueNotifyingHost(mode == 1 ? 1.0f : 0.0f);
                for (int block = 0; block < 30; ++block) {
                    int size = block % 2 ? 1025 : 127;
                    juce::AudioBuffer<float> audio(channelCount, size);
                    juce::MidiBuffer midi;
                    for (int c = 0; c < channelCount; ++c)
                        for (int i = 0; i < size; ++i) audio.setSample(c, i, 4.0f * std::sin(static_cast<float>(i * 0.03)));
                    audio.setSample(0, 3, std::numeric_limits<float>::quiet_NaN());
                    audio.setSample(0, 4, std::numeric_limits<float>::infinity());
                    audio.setSample(0, 5, std::numeric_limits<float>::denorm_min());
                    if (mode == 2) processor.processBlockBypassed(audio, midi); else processor.processBlock(audio, midi);
                    for (int c = 0; c < channelCount; ++c) for (int i = 0; i < size; ++i) {
                        float x = audio.getSample(c, i);
                        require(std::isfinite(x), "processBlock output must be finite including bypass");
                        require(std::abs(x) <= std::pow(10.0f, -1.0f/20.0f), "processBlock must honor -1 dBFS ceiling including bypass");
                        require(std::fpclassify(x) != FP_SUBNORMAL, "processBlock must flush denormals including bypass");
                    }
                }
                require(processor.faultCount.load() > 0, "Invalid input must be counted");
            }
            juce::MemoryBlock saved; processor.getStateInformation(saved);
            auto* amount = processor.parameters.getParameter("amount");
            require(amount != nullptr, "Correction parameter must exist");
            amount->setValueNotifyingHost(0.0f);
            processor.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
            require(std::abs(amount->getValue() - 0.85f) < 0.001f, "State must restore 85 percent correction");
            processor.releaseResources();
        }
    }
    std::cout << "PASS: processBlock, parameter bypass, host bypass, variable buffers, state restore\n";
}
