#include "Plugin.h"

MelodyProcessor::MelodyProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
    generated = mf::generate(current); playing = generated;
}
void MelodyProcessor::prepareToPlay(double rate, int) {
    sampleRateHz = rate > 0 ? rate : 44100; active.fill(false); wasPlaying = false;
}
bool MelodyProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}
void MelodyProcessor::update(mf::Settings s) {
    auto next = mf::generate(s);
    const juce::ScopedLock lock(guard);
    current = s; generated = next; ++revision;
}
mf::Settings MelodyProcessor::settings() { const juce::ScopedLock lock(guard); return current; }
mf::Pattern MelodyProcessor::pattern() { const juce::ScopedLock lock(guard); return generated; }
void MelodyProcessor::stopNotes(juce::MidiBuffer& midi) {
    for (int n = 0; n < 128; ++n) if (active[n]) {
        midi.addEvent(juce::MidiMessage::noteOff(1, n), 0); active[n] = false;
    }
}
void MelodyProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    audio.clear(); midi.clear();
    const int samples = audio.getNumSamples();
    if (samples <= 0) return;
    {
        const juce::ScopedTryLock lock(guard);
        if (lock.isLocked() && audioRevision != revision) {
            stopNotes(midi); playing = generated; audioRevision = revision; wasPlaying = false;
        }
    }
    auto* head = getPlayHead();
    if (!head) { if (wasPlaying) stopNotes(midi); wasPlaying = false; return; }
    auto position = head->getPosition();
    if (!position || !position->getIsPlaying() || !position->getPpqPosition() || !position->getBpm()) {
        if (wasPlaying) stopNotes(midi);
        wasPlaying = false; return;
    }
    const double ppq = *position->getPpqPosition(), bpm = *position->getBpm();
    if (!std::isfinite(ppq) || !std::isfinite(bpm) || bpm <= 0) { stopNotes(midi); wasPlaying = false; return; }
    const double perSample = bpm / (60.0 * sampleRateHz);
    const double end = ppq + samples * perSample;
    if (wasPlaying && std::abs(ppq - expectedPpq) > perSample * 2) stopNotes(midi);
    wasPlaying = true; expectedPpq = end;
    const auto firstLoop = static_cast<long long>(std::floor(ppq / playing.beats));
    const auto lastLoop = static_cast<long long>(std::floor(end / playing.beats));
    // Emit note-offs before note-ons at the same sample.
    for (int pass = 0; pass < 2; ++pass) for (auto loop = firstLoop; loop <= lastLoop; ++loop) {
        const double base = static_cast<double>(loop) * playing.beats;
        for (int i = 0; i < playing.count; ++i) {
            const auto& n = playing.notes[i];
            const double t = base + n.start + (pass == 0 ? n.length : 0.0);
            if (t >= ppq && t < end) {
                int offset = std::clamp(static_cast<int>(std::ceil((t - ppq) / perSample - 1e-8)), 0, samples - 1);
                if (pass == 0) {
                    midi.addEvent(juce::MidiMessage::noteOff(1, n.pitch), offset); active[n.pitch] = false;
                } else {
                    midi.addEvent(juce::MidiMessage::noteOn(1, n.pitch, static_cast<juce::uint8>(n.velocity)), offset);
                    active[n.pitch] = true;
                }
            }
        }
    }
    // Track notes sounding at the end of the block, including short notes
    // whose on and off events both occurred in this block.
    active.fill(false);
    for (auto loop = firstLoop; loop <= lastLoop; ++loop) {
        const double base = static_cast<double>(loop) * playing.beats;
        for (int i = 0; i < playing.count; ++i) {
            const auto& n = playing.notes[i];
            if (base + n.start < end && base + n.start + n.length >= end) active[n.pitch] = true;
        }
    }
}
void MelodyProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto s = settings(); juce::XmlElement x("MelodyForge");
    x.setAttribute("root",s.root); x.setAttribute("scale",s.scale); x.setAttribute("bars",s.bars);
    x.setAttribute("octave",s.octave); x.setAttribute("density",s.density);
    x.setAttribute("variation",s.variation); x.setAttribute("swing",s.swing);
    x.setAttribute("seed",s.seed); x.setAttribute("style",s.style); copyXmlToBinary(x,dest);
}
void MelodyProcessor::setStateInformation(const void* data, int size) {
    auto x = getXmlFromBinary(data,size); if (!x || !x->hasTagName("MelodyForge")) return;
    mf::Settings s;
    s.root = std::clamp(x->getIntAttribute("root",0),0,11);
    s.scale = std::clamp(x->getIntAttribute("scale",0),0,5);
    s.bars = std::clamp(x->getIntAttribute("bars",4),1,8);
    s.octave = std::clamp(x->getIntAttribute("octave",4),1,7);
    s.density = std::clamp(x->getIntAttribute("density",60),0,100);
    s.variation = std::clamp(x->getIntAttribute("variation",55),0,100);
    s.swing = std::clamp(x->getIntAttribute("swing",0),0,75);
    s.seed = x->getIntAttribute("seed",42); s.style = std::clamp(x->getIntAttribute("style",0),0,2); update(s);
}
bool MelodyProcessor::writeMidi(const juce::File& file) {
    auto p = pattern(); juce::MidiFile midi; midi.setTicksPerQuarterNote(960);
    juce::MidiMessageSequence seq;
    for (int i = 0; i < p.count; ++i) {
        auto n = p.notes[i];
        auto on = juce::MidiMessage::noteOn(1,n.pitch,static_cast<juce::uint8>(n.velocity));
        auto off = juce::MidiMessage::noteOff(1,n.pitch);
        on.setTimeStamp(n.start * 960); off.setTimeStamp((n.start+n.length)*960);
        seq.addEvent(on); seq.addEvent(off);
    }
    auto end = juce::MidiMessage::endOfTrack(); end.setTimeStamp(p.beats * 960); seq.addEvent(end);
    midi.addTrack(seq);
    juce::FileOutputStream stream(file);
    if (!stream.openedOk()) return false;
    if (!stream.setPosition(0) || !stream.truncate().wasOk()) return false;
    return midi.writeTo(stream);
}

namespace {
class ForgeEditor final : public juce::AudioProcessorEditor {
public:
    explicit ForgeEditor(MelodyProcessor& p) : AudioProcessorEditor(p), proc(p) {
        auto s = proc.settings();
        addCombo(root, {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, s.root);
        addCombo(scale, {"Major","Natural minor","Major pentatonic","Minor pentatonic","Dorian","Harmonic minor"}, s.scale);
        addCombo(bars, {"1 bar","2 bars","4 bars","8 bars"}, s.bars == 1 ? 0 : s.bars == 2 ? 1 : s.bars == 8 ? 3 : 2);
        addCombo(style, {"Balanced","Leaping","Flowing"}, s.style);
        for (auto* slider : {&octave,&density,&variation,&swing,&seed}) {
            addAndMakeVisible(slider); slider->setSliderStyle(juce::Slider::LinearHorizontal);
            slider->setTextBoxStyle(juce::Slider::TextBoxRight,false,52,22);
        }
        octave.setRange(1,7,1); octave.setValue(s.octave);
        density.setRange(0,100,1); density.setValue(s.density);
        variation.setRange(0,100,1); variation.setValue(s.variation);
        swing.setRange(0,75,1); swing.setValue(s.swing);
        seed.setRange(0,9999,1); seed.setValue(s.seed);
        for (auto* b : {&generate,&randomize,&exportButton}) addAndMakeVisible(b);
        generate.setButtonText("Generate"); randomize.setButtonText("New seed"); exportButton.setButtonText("Export MIDI");
        generate.onClick = [this] { regenerate(); };
        randomize.onClick = [this] { seed.setValue(juce::Random::getSystemRandom().nextInt(10000)); regenerate(); };
        exportButton.onClick = [this] {
            chooser = std::make_unique<juce::FileChooser>("Save MIDI",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Melody Forge.mid"),"*.mid");
            const auto safe = juce::Component::SafePointer<ForgeEditor>(this);
            chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                [safe](const juce::FileChooser& fc) {
                    if (safe && fc.getResult() != juce::File{}) {
                        if (!safe->proc.writeMidi(fc.getResult().withFileExtension("mid")))
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Export failed","Could not write the MIDI file.");
                    }
                });
        };
        setSize(760,540);
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff171b25));
        g.setColour(juce::Colour(0xffedf2fa)); g.setFont(juce::Font(26.0f,juce::Font::bold));
        g.drawText("MELODY FORGE",20,12,400,34,juce::Justification::centredLeft);
        g.setFont(14.0f); g.setColour(juce::Colour(0xffb7c4d6));
        const char* labels[] = {"Key","Scale","Length","Contour","Octave","Density %","Variation %","Swing %","Seed"};
        for (int i=0;i<9;++i) {
            int col = i < 4 ? i : (i-4)%3;
            int row = i < 4 ? 0 : (i-4)/3+1;
            g.drawText(labels[i],20+col*180,55+row*68,170,20,juce::Justification::centredLeft);
        }
        auto area = juce::Rectangle<float>(20,272,720,190);
        g.setColour(juce::Colour(0xff222a38)); g.fillRoundedRectangle(area,6);
        auto p = proc.pattern(); int lo=127, hi=0;
        for(int i=0;i<p.count;++i) { lo=std::min(lo,p.notes[i].pitch); hi=std::max(hi,p.notes[i].pitch); }
        lo -= 2; hi += 2; float h=area.getHeight() / static_cast<float>(hi-lo+1);
        g.setColour(juce::Colour(0xff354254));
        for(int b=1;b<static_cast<int>(p.beats);++b) {
            float x=area.getX()+area.getWidth()*static_cast<float>(b/p.beats);
            g.drawVerticalLine(static_cast<int>(x),area.getY(),area.getBottom());
        }
        g.setColour(juce::Colour(0xff62dbc5));
        for(int i=0;i<p.count;++i) {
            auto n=p.notes[i]; float x=area.getX()+area.getWidth()*static_cast<float>(n.start/p.beats);
            float y=area.getBottom()-h*(n.pitch-lo+1);
            g.fillRoundedRectangle(x,y,std::max(2.0f,area.getWidth()*static_cast<float>(n.length/p.beats)-1),std::max(2.0f,h-1),2);
        }
    }
    void resized() override {
        juce::ComboBox* boxes[] = {&root,&scale,&bars,&style};
        for(int i=0;i<4;++i) boxes[i]->setBounds(20+i*180,77,164,28);
        juce::Slider* sliders[] = {&octave,&density,&variation,&swing,&seed};
        for(int i=0;i<5;++i) sliders[i]->setBounds(20+(i%3)*240,145+(i/3)*68,220,28);
        generate.setBounds(20,480,150,38); randomize.setBounds(180,480,130,38);
        exportButton.setBounds(320,480,150,38);
    }
private:
    MelodyProcessor& proc;
    juce::ComboBox root,scale,bars,style;
    juce::Slider octave,density,variation,swing,seed;
    juce::TextButton generate,randomize,exportButton;
    std::unique_ptr<juce::FileChooser> chooser;
    void addCombo(juce::ComboBox& box, std::initializer_list<const char*> items, int selected) {
        addAndMakeVisible(box); int id=1; for(auto item:items) box.addItem(item,id++);
        box.setSelectedItemIndex(selected,juce::dontSendNotification);
    }
    void regenerate() {
        mf::Settings s; s.root=root.getSelectedItemIndex(); s.scale=scale.getSelectedItemIndex();
        const int lengths[] = {1,2,4,8}; s.bars=lengths[std::clamp(bars.getSelectedItemIndex(),0,3)];
        s.style=style.getSelectedItemIndex(); s.octave=static_cast<int>(octave.getValue());
        s.density=static_cast<int>(density.getValue()); s.variation=static_cast<int>(variation.getValue());
        s.swing=static_cast<int>(swing.getValue()); s.seed=static_cast<int>(seed.getValue());
        proc.update(s); repaint();
    }
};
}
juce::AudioProcessorEditor* MelodyProcessor::createEditor() { return new ForgeEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MelodyProcessor(); }
