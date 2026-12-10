#include "PluginEditor.h"

#include "RomData.h"
#include "Voice.h"
#include "ui/Theme.h"

#include <lloydstellar/UpdateCheck.h>

#include <array>
#include <bitset>
#include <cstring>
#include <functional>

using namespace theme;
namespace V = pss::voice;

namespace
{
// The DIGITAL SYNTHESIZER parameters, in the order of the instrument's own
// display numbers 0 to 8.
const char* const kPanelIds[9] = { "attack1", "attack2", "decay1", "decay2", "freq1", "freq2", "feedback", "modLevel", "totalLevel" };
const char* const kPanelNames[9] = { "Attack", "Attack", "Decay", "Decay", "Frequency", "Frequency", "Feedback", "Mod level", "Total level" };
const int kPanelOp[9] = { 0, 1, 0, 1, 0, 1, -1, -1, -1 };

// the 49 keys run from C1 to C5 in Yamaha naming (C3 = MIDI 60)
constexpr int kFirstKeyNote = 36;

juce::String pad2(int n)
{
    return juce::String(n).paddedLeft('0', 2);
}

juce::Font tracked(juce::Font f, float tracking)
{
    return f.withExtraKerningFactor(tracking);
}

void drawLabel(juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Font f, juce::Colour c,
          juce::Justification j = juce::Justification::centredLeft)
{
    g.setFont(f);
    g.setColour(c);
    g.drawText(s, r, j, false);
}

// ---------------------------------------------------------------- seven segments
void drawSeven(juce::Graphics& g, const juce::String& s, float x, float y, float h)
{
    static const char* const segs[] = { "abcdef", "bc", "abdeg", "abcdg", "bcfg", "acdfg", "acdefg", "abc", "abcdefg", "abcdfg" };
    const float w = h * 0.56f, th = w * 0.2f, gp = th * 0.18f, gap = h * 0.2f;
    auto hseg = [&](float yy)
    {
        juce::Path p;
        p.startNewSubPath(th / 2 + gp, yy);
        p.lineTo(th + gp, yy - th / 2); p.lineTo(w - th - gp, yy - th / 2); p.lineTo(w - th / 2 - gp, yy);
        p.lineTo(w - th - gp, yy + th / 2); p.lineTo(th + gp, yy + th / 2); p.closeSubPath();
        return p;
    };
    auto vseg = [&](float xx, float y0, float y1)
    {
        juce::Path p;
        p.startNewSubPath(xx, y0 + gp);
        p.lineTo(xx + th / 2, y0 + th / 2 + gp); p.lineTo(xx + th / 2, y1 - th / 2 - gp); p.lineTo(xx, y1 - gp);
        p.lineTo(xx - th / 2, y1 - th / 2 - gp); p.lineTo(xx - th / 2, y0 + th / 2 + gp); p.closeSubPath();
        return p;
    };
    const float top = th / 2, mid = h / 2, bot = h - th / 2, l = th / 2, r = w - th / 2;
    const juce::Path seg[7] = { hseg(top), vseg(r, top, mid), vseg(r, mid, bot), hseg(bot), vseg(l, mid, bot), vseg(l, top, mid), hseg(mid) };
    for (int i = 0; i < s.length(); ++i)
    {
        const juce::juce_wchar ch = s[i];
        const juce::String on = (ch >= '0' && ch <= '9') ? segs[ch - '0'] : (ch == '-' ? "g" : "");
        const auto tf = juce::AffineTransform::shear(-0.1f, 0.0f).translated(x + h * 0.08f + i * (w + gap), y);
        for (int k = 0; k < 7; ++k)
        {
            g.setColour(on.containsChar(juce::juce_wchar('a' + k)) ? led : ledOff);
            g.fillPath(seg[k], tf);
        }
    }
}

// ---------------------------------------------------------------- parameters
// A parameter seen from the editor: an attachment plus its current value.
struct Bound
{
    Bound(juce::RangedAudioParameter& p, std::function<void()> onChange)
        : param(p), changed(std::move(onChange)),
          att(p, [this](float v) { value = v; if (changed) changed(); })
    {
        att.sendInitialUpdate();
    }
    int i() const { return juce::roundToInt(value); }
    float lo() const { return param.getNormalisableRange().start; }
    float hi() const { return param.getNormalisableRange().end; }
    void set(float v) { att.setValueAsCompleteGesture(juce::jlimit(lo(), hi(), v)); }

    juce::RangedAudioParameter& param;
    std::function<void()> changed;
    float value = 0.0f;
    juce::ParameterAttachment att;
};

// Vertical or horizontal drag on a parameter, as one host gesture.
struct Drag
{
    Bound* target = nullptr;
    float start = 0.0f;
    float pxPerStep = 4.0f;
    bool horizontal = false;

    void begin(Bound& b, float steps)
    {
        target = &b;
        start = b.value;
        pxPerStep = steps;
        b.att.beginGesture();
    }
    void move(const juce::MouseEvent& e)
    {
        if (target == nullptr)
            return;
        const float d = horizontal ? float(e.getDistanceFromDragStartX()) : float(-e.getDistanceFromDragStartY());
        const float v = juce::jlimit(target->lo(), target->hi(), start + std::round(d / pxPerStep));
        target->att.setValueAsPartOfGesture(v);
    }
    void end()
    {
        if (target != nullptr)
            target->att.endGesture();
        target = nullptr;
    }
};

struct Model
{
    explicit Model(PluginProcessor& p) : proc(p)
    {
        auto bind = [this](const char* id) { return std::make_unique<Bound>(*proc.params.getParameter(id), [this] { if (changed) changed(); }); };
        voice = bind("voice");
        for (int k = 0; k < 9; ++k)
            panel[size_t(k)] = bind(kPanelIds[k]);
        vib = bind("vibrato"); sus = bind("sustain"); rev = bind("reverb"); por = bind("portamento");
        tune = bind("tuning"); bend = bind("bendRange"); gain = bind("gain");
        sub = bind("sub"); subLevel = bind("subLevel");
        fType = bind("filterType"); fMode = bind("filterMode"); fCut = bind("filterCutoff"); fRes = bind("filterResonance");
    }

    PluginProcessor& proc;
    std::function<void()> changed;
    std::unique_ptr<Bound> voice, vib, sus, rev, por, tune, bend, gain, sub, subLevel;
    std::unique_ptr<Bound> fType, fMode, fCut, fRes;
    std::array<std::unique_ptr<Bound>, 9> panel;
    int selected = 0;
    bool deep = false;
    int tab = 0; // bank shown in the voice chart

    int program() const { return voice->i(); }
    int bank() const { return program() / PluginProcessor::kBankSize; }
    int slot() const { return program() % PluginProcessor::kBankSize; }

    // previous or next voice in the bank that is playing, skipping empty slots
    void step(int delta)
    {
        const int base = bank() * PluginProcessor::kBankSize;
        for (int k = 1; k <= PluginProcessor::kBankSize; ++k)
        {
            const int s = (slot() + delta * k + PluginProcessor::kBankSize * 2) % PluginProcessor::kBankSize;
            if (proc.programExists(base + s))
            {
                voice->set(float(base + s));
                return;
            }
        }
    }
};

// ---------------------------------------------------------------- top bar
struct TopBar : juce::Component
{
    explicit TopBar(Model& m) : model(m), logo(image("logo.png")) {}

    const juce::Rectangle<float> voiceWin { 452, 28, 74, 56 }, dataWin { 660, 28, 104, 56 };
    const juce::Rectangle<float> logoRect { 18, 14, 263, 64 }, updateRect { 296, 32, 136, 28 };
    const juce::Rectangle<float> vDown { 560, 34, 34, 30 }, vUp { 598, 34, 34, 30 };
    const juce::Rectangle<float> dDown { 790, 34, 34, 30 }, dUp { 828, 34, 34, 30 };

    void paint(juce::Graphics& g) override
    {
        auto& F = Fonts::get();
        g.fillAll(ground);
        g.setColour(rule);
        g.fillRect(0.0f, 91.0f, 960.0f, 1.0f);
        g.drawImage(logo, logoRect, juce::RectanglePlacement::xLeft | juce::RectanglePlacement::onlyReduceInSize);
        if (update.isNotEmpty())
        {
            // a newer version on lloydstellar.nl: click to go to the download page
            const bool hot = updateRect.contains(mouse) && isMouseOver();
            g.setColour(hot ? orange : orange.withAlpha(0.7f));
            g.drawRoundedRectangle(updateRect.reduced(0.5f), 3.0f, 1.0f);
            drawLabel(g, "UPDATE " + update, updateRect, tracked(F.panelSemi(12), 0.14f), hot ? text : orange,
                      juce::Justification::centred);
        }

        const int sel = model.selected;
        const juce::String plabel = juce::String(sel) + " " + juce::String(kPanelNames[sel]).toUpperCase()
                                    + (kPanelOp[sel] < 0 ? "" : " OP" + juce::String(kPanelOp[sel] + 1));
        drawLabel(g, "VOICE", { 452, 10, 120, 16 }, tracked(F.panelSemi(12), 0.14f), textDim);
        drawLabel(g, plabel, { 660, 10, 220, 16 }, tracked(F.panelSemi(12), 0.14f), textDim);
        for (auto win : { voiceWin, dataWin })
        {
            g.setColour(juce::Colour(0xff050406));
            g.fillRoundedRectangle(win, 3.0f);
            g.setColour(rule);
            g.drawRoundedRectangle(win.reduced(0.5f), 3.0f, 1.0f);
        }
        drawSeven(g, pad2(model.slot()), voiceWin.getX() + 8, voiceWin.getY() + 8, 40);
        drawSeven(g, juce::String(model.panel[size_t(sel)]->i()).paddedLeft(' ', 3), dataWin.getX() + 6, dataWin.getY() + 8, 40);

        for (auto [r, label] : { std::pair { vDown, "-" }, { vUp, "+" }, { dDown, "-" }, { dUp, "+" } })
        {
            const bool hot = r.contains(mouse) && isMouseOver();
            g.setColour(isMouseButtonDown() && hot ? blue : step3);
            g.fillRoundedRectangle(r, 3.0f);
            g.setColour(hot ? blue : juce::Colour(0xff2d3242));
            g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);
            drawLabel(g, label, r, F.panel(20, true), text, juce::Justification::centred);
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        mouse = e.position;
        const bool overDisplay = voiceWin.contains(mouse) || dataWin.contains(mouse);
        const bool overLink = logoRect.contains(mouse) || (update.isNotEmpty() && updateRect.contains(mouse));
        setMouseCursor(overDisplay ? juce::MouseCursor::UpDownResizeCursor
                       : overLink  ? juce::MouseCursor::PointingHandCursor
                                   : juce::MouseCursor::NormalCursor);
        repaint();
    }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    void mouseUp(const juce::MouseEvent&) override
    {
        drag.end();
        draggingVoice = false;
        repaint();
    }

    // drag the displays up or down to change the voice or the parameter value
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (draggingVoice)
        {
            const int steps = -e.getDistanceFromDragStartY() / 8;
            if (steps != voiceSteps)
            {
                model.step(steps - voiceSteps);
                voiceSteps = steps;
            }
            return;
        }
        drag.move(e);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        mouse = e.position;
        if (logoRect.contains(mouse) && onLogo)
        {
            onLogo(localAreaToGlobal(logoRect.toNearestInt()));
            return;
        }
        if (update.isNotEmpty() && updateRect.contains(mouse) && onUpdate)
        {
            onUpdate();
            return;
        }
        if (voiceWin.contains(mouse))
        {
            draggingVoice = true;
            voiceSteps = 0;
            return;
        }
        if (dataWin.contains(mouse))
        {
            drag.horizontal = false;
            drag.begin(*model.panel[size_t(model.selected)], 4.0f);
            return;
        }
        auto& p = *model.panel[size_t(model.selected)];
        if (vDown.contains(mouse)) model.step(-1);
        if (vUp.contains(mouse)) model.step(1);
        if (dDown.contains(mouse)) p.set(p.value - 1);
        if (dUp.contains(mouse)) p.set(p.value + 1);
        repaint();
    }

    Model& model;
    juce::Image logo;
    juce::String update; // newer version on lloydstellar.nl, or empty
    std::function<void(juce::Rectangle<int>)> onLogo;
    std::function<void()> onUpdate;
    juce::Point<float> mouse;
    Drag drag;
    bool draggingVoice = false;
    int voiceSteps = 0;
};

// ---------------------------------------------------------------- voice chart
struct VoiceChart : juce::Component
{
    explicit VoiceChart(Model& m) : model(m) {}

    static constexpr int kBank = PluginProcessor::kBankSize;
    const char* const tabNames[3] = { "FACTORY", "TECHNO/ELECTRO", "USER" };

    juce::Rectangle<float> tabRect(int i) const
    {
        const float x[] = { 62, 128, 236 }, w[] = { 62, 104, 46 };
        return { x[i], 4, w[i], 20 };
    }
    const juce::Rectangle<float> saveRect { 514, 4, 64, 20 };
    juce::Rectangle<float> actionRect(int i) const { return { 10 + float(i) * 84, 370, 78, 22 }; }

    juce::Rectangle<float> cell(int i) const
    {
        const float x0 = 10, y0 = 30, colW = (588 - 20 - 4 * 4) / 5.0f, rowH = (364 - 30) / 20.0f;
        return { x0 + float(i / 20) * (colW + 4), y0 + float(i % 20) * rowH, colW, rowH };
    }

    // the USER slot the actions work on: the playing voice, when it is in the USER bank
    int userSlot() const { return model.bank() == PluginProcessor::kUserBank ? model.slot() : -1; }

    void button(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& label, bool enabled, bool on = false)
    {
        auto& F = Fonts::get();
        const bool hot = enabled && r.contains(mouse) && isMouseOver();
        g.setColour(on ? blue.withAlpha(0.12f) : hot ? step3 : step2);
        g.fillRoundedRectangle(r, 3.0f);
        g.setColour(on || hot ? blue : rule);
        g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);
        drawLabel(g, label, r, tracked(F.panelSemi(12), 0.08f), enabled ? text : textFaint, juce::Justification::centred);
    }

    void paint(juce::Graphics& g) override
    {
        auto& F = Fonts::get();
        g.setColour(step1);
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
        g.setColour(rule);
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 4.0f, 1.0f);
        drawLabel(g, "VOICE", { 12, 6, 50, 16 }, tracked(F.panel(12, true), 0.14f), textDim);
        for (int i = 0; i < 3; ++i)
        {
            const bool on = model.tab == i;
            if (on)
            {
                g.setColour(blue);
                g.drawRoundedRectangle(tabRect(i).reduced(0.5f), 3.0f, 1.0f);
            }
            drawLabel(g, tabNames[i], tabRect(i), tracked(F.panelSemi(12), 0.08f),
                      on || tabRect(i).contains(mouse) ? text : textDim, juce::Justification::centred);
        }
        button(g, saveRect, "SAVE", true);

        const int base = model.tab * kBank;
        const bool playingHere = model.bank() == model.tab;
        for (int i = 0; i < kBank; ++i)
        {
            auto r = cell(i);
            const bool exists = model.proc.programExists(base + i);
            const bool cur = playingHere && i == model.slot();
            if (exists && (cur || i == hover))
            {
                g.setColour(cur ? orange.withAlpha(0.16f) : step3);
                g.fillRoundedRectangle(r, 2.0f);
            }
            drawLabel(g, pad2(i), r.withTrimmedLeft(3).withWidth(16), F.panelSemi(11.5f), cur ? orange : textFaint);
            const auto name = exists ? model.proc.programName(base + i).fromFirstOccurrenceOf(pad2(i) + " ", false, false) : juce::String("-");
            const bool init = model.tab == PluginProcessor::kUserBank && name == UserBank::kInitName;
            drawLabel(g, name.toUpperCase(), r.withTrimmedLeft(22), F.panel(11.5f),
                      cur || i == hover ? text : (init || !exists) ? textFaint : chartText);
        }

        if (model.tab == PluginProcessor::kUserBank)
        {
            const bool can = userSlot() >= 0;
            button(g, actionRect(0), "RENAME", can);
            button(g, actionRect(1), "DELETE", can && !model.proc.userBank.isInit(userSlot()));
            button(g, actionRect(2), "MOVE UP", can && userSlot() > 0);
            button(g, actionRect(3), "MOVE DOWN", can && userSlot() < kBank - 1);
            if (!can)
                drawLabel(g, "Pick a USER voice to rename, delete or move it.", { 350, 370, 230, 22 }, F.body(11.5f), textFaint);
        }
        else
        {
            drawLabel(g, "Edit a voice and press SAVE to keep it in the USER bank.", { 10, 370, 560, 22 }, F.body(11.5f), textFaint);
        }
    }

    int indexAt(juce::Point<float> p) const
    {
        for (int i = 0; i < kBank; ++i)
            if (cell(i).contains(p))
                return i;
        return -1;
    }
    void mouseMove(const juce::MouseEvent& e) override
    {
        mouse = e.position;
        const int h = indexAt(e.position);
        hover = model.proc.programExists(model.tab * kBank + h) ? h : -1;
        repaint();
    }
    void mouseExit(const juce::MouseEvent&) override { hover = -1; mouse = {}; repaint(); }

    void mouseDown(const juce::MouseEvent& e) override
    {
        for (int i = 0; i < 3; ++i)
            if (tabRect(i).contains(e.position))
            {
                model.tab = i;
                repaint();
                return;
            }
        if (saveRect.contains(e.position)) { openSave(); return; }
        if (const int i = indexAt(e.position); i >= 0 && model.proc.programExists(model.tab * kBank + i))
        {
            model.voice->set(float(model.tab * kBank + i));
            return;
        }
        const int slot = userSlot();
        if (model.tab != PluginProcessor::kUserBank || slot < 0)
            return;
        if (actionRect(0).contains(e.position)) openRename(slot);
        if (actionRect(1).contains(e.position) && !model.proc.userBank.isInit(slot)) openDelete(slot);
        if (actionRect(2).contains(e.position)) move(slot, -1);
        if (actionRect(3).contains(e.position)) move(slot, 1);
    }

    // ---- actions
    juce::AlertWindow* dialog(const juce::String& title, const juce::String& message)
    {
        auto* w = new juce::AlertWindow(title, message, juce::MessageBoxIconType::NoIcon);
        auto* content = getParentComponent();
        content->addAndMakeVisible(w);
        return w;
    }

    void show(juce::AlertWindow* w, std::function<void(int)> done)
    {
        w->setSize(juce::jmax(w->getWidth(), 360), w->getHeight());
        w->setCentrePosition(getParentComponent()->getLocalBounds().getCentre());
        w->enterModalState(true, juce::ModalCallbackFunction::create(std::move(done)), true);
    }

    static void nameField(juce::AlertWindow* w, const juce::String& initial)
    {
        w->addTextEditor("name", initial, "Name");
        auto* ed = w->getTextEditor("name");
        ed->setInputRestrictions(16);
        ed->selectAll();
    }

    void openSave()
    {
        auto* w = dialog("Save to USER bank", "Name the voice and pick a slot.");
        const auto current = model.proc.programName(model.program()).fromFirstOccurrenceOf(pad2(model.slot()) + " ", false, false);
        nameField(w, current == UserBank::kInitName ? juce::String() : current.toUpperCase());
        juce::StringArray slots;
        for (int i = 0; i < kBank; ++i)
            slots.add(pad2(i) + "  " + model.proc.userBank.name(i));
        w->addComboBox("slot", slots, "Slot");
        const int preferred = userSlot() >= 0 ? userSlot() : juce::jmax(0, model.proc.userBank.firstInit());
        w->getComboBoxComponent("slot")->setSelectedItemIndex(preferred, juce::dontSendNotification);
        w->addButton("SAVE", 1, juce::KeyPress(juce::KeyPress::returnKey));
        w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        juce::Component::SafePointer<VoiceChart> self(this);
        show(w, [self, w](int result)
        {
            if (result != 1 || self == nullptr)
                return;
            const int slot = w->getComboBoxComponent("slot")->getSelectedItemIndex();
            self->model.proc.saveToUser(juce::jmax(0, slot), w->getTextEditorContents("name"));
            self->model.tab = PluginProcessor::kUserBank;
            self->repaint();
        });
    }

    void openRename(int slot)
    {
        auto* w = dialog("Rename", "New name for USER " + pad2(slot) + ".");
        nameField(w, model.proc.userBank.name(slot));
        w->addButton("RENAME", 1, juce::KeyPress(juce::KeyPress::returnKey));
        w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        juce::Component::SafePointer<VoiceChart> self(this);
        show(w, [self, w, slot](int result)
        {
            if (result == 1 && self != nullptr)
            {
                self->model.proc.userBank.rename(slot, w->getTextEditorContents("name"));
                self->repaint();
            }
        });
    }

    void openDelete(int slot)
    {
        auto* w = dialog("Delete", "Delete USER " + pad2(slot) + " " + model.proc.userBank.name(slot) + "? The slot goes back to INIT.");
        w->addButton("DELETE", 1, juce::KeyPress(juce::KeyPress::returnKey));
        w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        juce::Component::SafePointer<VoiceChart> self(this);
        show(w, [self, slot](int result)
        {
            if (result == 1 && self != nullptr)
            {
                self->model.proc.userBank.clear(slot);
                self->model.proc.reloadCurrentProgram();
                self->repaint();
            }
        });
    }

    void move(int slot, int delta)
    {
        const int to = model.proc.userBank.move(slot, delta);
        if (to != slot)
            model.proc.followMovedProgram(PluginProcessor::kUserBank * kBank + to);
        repaint();
    }

    Model& model;
    int hover = -1;
    juce::Point<float> mouse;
};

// ---------------------------------------------------------------- synth section
// One row of the deep edit page: a field of the voice record, or a panel
// parameter when the panel already owns that field.
struct DeepRow
{
    const char* name;
    int op;          // 0 modulator, 1 carrier, -1 common
    int min, max;
    int panel;       // index into Model::panel, or -1
    std::function<int(const pss::VoiceRecord&)> get;
    std::function<void(pss::VoiceRecord&, int)> set;
    bool inverted = false;
};

std::vector<DeepRow> deepRows()
{
    std::vector<DeepRow> rows;
    for (int o = 0; o < 2; ++o)
    {
        auto f = [o](int idx, int shift, int bits)
        {
            return std::pair { std::function<int(const pss::VoiceRecord&)>([=](const pss::VoiceRecord& v) { return V::field(v, idx + o, shift, bits); }),
                               std::function<void(pss::VoiceRecord&, int)>([=](pss::VoiceRecord& v, int x) { V::setField(v, idx + o, shift, bits, x); }) };
        };
        auto add = [&](const char* name, int mn, int mx, int panel, std::pair<std::function<int(const pss::VoiceRecord&)>, std::function<void(pss::VoiceRecord&, int)>> gs, bool inv = false)
        {
            rows.push_back({ name, o, mn, mx, panel, gs.first, gs.second, inv });
        };
        add("Frequency", 0, 15, 4 + o, f(V::kModDtMul, 0, 4));
        // fine detune: sign bit 3 of the nibble, magnitude in bits 0-2
        rows.push_back({ "Fine detune", o, -7, 7, -1,
                         [o](const pss::VoiceRecord& v) { const int n = V::field(v, V::kModDtMul + o, 4, 4); return n > 7 ? -(n - 8) : n; },
                         [o](pss::VoiceRecord& v, int x) { V::setField(v, V::kModDtMul + o, 4, 4, x < 0 ? 8 - x : x); } });
        add("Coarse +600c", 0, 1, -1, f(V::kModAmD1r, 6, 1));
        add("Attack", 0, 63, 0 + o, f(V::kModRksAr, 0, 6));
        add("Decay 1", 0, 63, -1, f(V::kModAmD1r, 0, 6));
        add("Sustain level", 0, 15, -1, f(V::kModD1lRr, 4, 4), true);
        add("Decay 2", 0, 63, 2 + o, f(V::kModWaveD2r, 0, 6));
        add("Release", 0, 15, -1, f(V::kModD1lRr, 0, 4));
        add("Sustain rel.", 0, 15, -1, f(V::kModSrr, 0, 4));
        add("Rate scaling", 0, 3, -1, f(V::kModRksAr, 6, 2));
        add("Level scale lo", 0, 15, -1, f(V::kModLks, 0, 4));
        add("Level scale hi", 0, 15, -1, f(V::kModLks, 4, 4));
        add("AM enable", 0, 1, -1, f(V::kModAmD1r, 7, 1));
    }
    auto common = [&](const char* name, int mn, int mx, int panel, int idx, int shift, int bits)
    {
        rows.push_back({ name, -1, mn, mx, panel,
                         [=](const pss::VoiceRecord& v) { return V::field(v, idx, shift, bits); },
                         [=](pss::VoiceRecord& v, int x) { V::setField(v, idx, shift, bits, x); } });
    };
    common("Feedback", 0, 7, 6, V::kFeedback, 3, 3);
    common("PM sens", 0, 7, -1, V::kPmsAms, 4, 3);
    common("AM sens", 0, 3, -1, V::kPmsAms, 0, 2);
    common("Vib delay", 0, 127, -1, V::kVibratoDelay, 0, 7);
    return rows;
}

void waveIcon(juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c)
{
    juce::Path p;
    for (int x = 0; x <= 24; ++x)
    {
        float s = std::sin(float(x) / 24.0f * juce::MathConstants<float>::twoPi);
        if (i == 1 || i == 3) s = (s < 0 ? -1.0f : 1.0f) * s * s;
        if ((i == 2 || i == 3) && s < 0) s = 0;
        const juce::Point<float> pt { r.getX() + 2 + float(x) * (r.getWidth() - 4) / 24.0f, r.getCentreY() - s * r.getHeight() * 0.38f };
        if (x == 0) p.startNewSubPath(pt); else p.lineTo(pt);
    }
    g.setColour(c);
    g.strokePath(p, juce::PathStrokeType(1.2f));
}

struct SynthPanel : juce::Component
{
    explicit SynthPanel(Model& m) : model(m), rows(deepRows()) {}

    const juce::Rectangle<float> tabPanel { 200, 4, 50, 20 }, tabDeep { 252, 4, 64, 20 };
    const juce::Rectangle<float> randomRect { 246, 50 + 14 * 19, 68, 17 };

    juce::Rectangle<float> row(int k) const { return { 10, 30 + float(k) * 33, 304, 30 }; }

    // deep page: operator rows in two columns, common rows below
    juce::Rectangle<float> deepRect(size_t i) const
    {
        const auto& r = rows[i];
        if (r.op >= 0)
        {
            const int k = int(i) % 13;
            return { 10 + float(r.op) * 156, 50 + float(k) * 19, 148, 19 };
        }
        const int k = int(i) - 26;
        return { 10 + float(k % 2) * 156, 50 + 14 * 19 + 22 + float(k / 2) * 19, 148, 19 };
    }

    int value(const DeepRow& r, const pss::VoiceRecord& v) const
    {
        return r.panel >= 0 ? model.panel[size_t(r.panel)]->i() : r.get(v);
    }

    void paint(juce::Graphics& g) override
    {
        auto& F = Fonts::get();
        auto b = getLocalBounds().toFloat();
        g.setColour(step2);
        g.fillRoundedRectangle(b, 4.0f);
        g.setColour(rule);
        g.drawRoundedRectangle(b.reduced(0.5f), 4.0f, 1.0f);
        drawLabel(g, "DIGITAL SYNTHESIZER", { 12, 5, 180, 16 }, tracked(F.panel(12, true), 0.14f), textDim);
        for (auto [r, label, on] : { std::tuple { tabPanel, "PANEL", !model.deep }, { tabDeep, "DEEP EDIT", model.deep } })
        {
            if (on)
            {
                g.setColour(blue);
                g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);
            }
            drawLabel(g, label, r, tracked(F.panelSemi(12), 0.08f), on ? text : textDim, juce::Justification::centred);
        }
        const auto v = model.proc.currentVoice();
        if (model.deep)
            paintDeep(g, v);
        else
            paintPanel(g, v);
    }

    void paintPanel(juce::Graphics& g, const pss::VoiceRecord& v)
    {
        auto& F = Fonts::get();
        for (int k = 0; k < 9; ++k)
        {
            auto r = row(k);
            const bool sel = k == model.selected;
            if (sel || k == hover)
            {
                g.setColour(sel ? blue.withAlpha(0.10f) : step3);
                g.fillRoundedRectangle(r, 3.0f);
            }
            if (sel)
            {
                g.setColour(blue);
                g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);
            }
            juce::Rectangle<float> box { r.getX() + 6, r.getCentreY() - 9, 18, 18 };
            g.setColour(sel ? orange : juce::Colour(0xff3a4052));
            g.drawRoundedRectangle(box.reduced(0.5f), 2.0f, 1.0f);
            drawLabel(g, juce::String(k), box, F.panel(11.5f, true), sel ? orange : textDim, juce::Justification::centred);
            drawLabel(g, juce::String(kPanelNames[k]).toUpperCase(), r.withTrimmedLeft(34), tracked(F.panel(15), 0.03f), juce::Colour(0xffcfd4e2));
            if (kPanelOp[k] >= 0)
                drawLabel(g, "OP" + juce::String(kPanelOp[k] + 1), r.withTrimmedLeft(220).withWidth(40), tracked(F.panelSemi(11), 0.08f), textFaint);
            drawLabel(g, juce::String(model.panel[size_t(k)]->i()), r.withTrimmedRight(8), F.panelSemi(15), text, juce::Justification::centredRight);
        }
        // envelopes of both operators, after the drawing in Martin Tarenskeen's Ctrlr editor
        const juce::Rectangle<float> eg { 10, 400 - 10 - 58, 304, 58 };
        g.setColour(rule);
        g.fillRect(eg.getX(), eg.getY(), eg.getWidth(), 1.0f);
        g.fillRect(eg.getX() + eg.getWidth() * 0.75f, eg.getY(), 1.0f, eg.getHeight());
        for (int o = 0; o < 2; ++o)
        {
            const int ar = V::field(v, V::kModRksAr + o, 0, 6), d1r = V::field(v, V::kModAmD1r + o, 0, 6);
            const int d1l = V::field(v, V::kModD1lRr + o, 4, 4), d2r = V::field(v, V::kModWaveD2r + o, 0, 6);
            const int rr = V::field(v, V::kModD1lRr + o, 0, 4);
            const float w = eg.getWidth(), h = eg.getHeight() - 4, top = 6, xf = w / 315.0f;
            const float x1 = xf * float(63 - ar), x2 = juce::jmin(x1 + xf * float(63 - d1r), w * 0.75f), x3 = w * 0.75f;
            const float x4 = juce::jmin(x3 + xf * float(60 - 4 * rr), w);
            const float y2 = h - (h - top) / 15.0f * float(15 - d1l), y3 = y2 + (h - y2) / 63.0f * float(d2r);
            juce::Path p;
            p.startNewSubPath(eg.getX(), eg.getY() + h);
            p.lineTo(eg.getX() + x1, eg.getY() + top);
            p.lineTo(eg.getX() + x2, eg.getY() + y2);
            p.lineTo(eg.getX() + x3, eg.getY() + y3);
            p.lineTo(eg.getX() + x4, eg.getY() + h);
            g.setColour(o == 0 ? egModulator : blueText);
            g.strokePath(p, juce::PathStrokeType(1.4f));
        }
    }

    void paintDeep(juce::Graphics& g, const pss::VoiceRecord& v)
    {
        auto& F = Fonts::get();
        for (int o = 0; o < 2; ++o)
        {
            const float x = 10 + float(o) * 156;
            drawLabel(g, o == 0 ? "OP1 MODULATOR" : "OP2 CARRIER", { x, 30, 148, 14 }, tracked(F.panel(11, true), 0.14f), textDim);
            g.setColour(rule);
            g.fillRect(x, 45.0f, 148.0f, 1.0f);
        }
        drawLabel(g, "COMMON", { 10, 50 + 14 * 19 + 4, 148, 14 }, tracked(F.panel(11, true), 0.14f), textDim);
        {
            const bool hot = randomRect.contains(mouse) && isMouseOver();
            g.setColour(hot ? step3 : step1);
            g.fillRoundedRectangle(randomRect, 3.0f);
            g.setColour(hot ? blue : rule);
            g.drawRoundedRectangle(randomRect.reduced(0.5f), 3.0f, 1.0f);
            drawLabel(g, "RANDOM", randomRect, tracked(F.panelSemi(11.5f), 0.08f), text, juce::Justification::centred);
        }
        g.setColour(rule);
        g.fillRect(10.0f, 50.0f + 14 * 19 + 19, 304.0f, 1.0f);

        for (size_t i = 0; i < rows.size(); ++i)
        {
            const auto& r = rows[i];
            auto rr = deepRect(i);
            const int x = value(r, v);
            const bool hot = int(i) == deepHover;
            drawLabel(g, r.name, rr.withWidth(70), F.panel(12.5f), hot ? text : juce::Colour(0xffcfd4e2));
            juce::Rectangle<float> bar { rr.getX() + 72, rr.getCentreY() - 2, 50, 4 };
            g.setColour(step3);
            g.fillRoundedRectangle(bar, 2.0f);
            g.setColour(blue);
            g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * float(x - r.min) / float(r.max - r.min)), 2.0f);
            drawLabel(g, juce::String(r.inverted ? 15 - x : x), rr.withTrimmedLeft(124), F.panelSemi(12.5f), text, juce::Justification::centredRight);
        }
        // waveform selectors sit in the free row under each operator column
        for (int o = 0; o < 2; ++o)
            drawLabel(g, "Waveform", { 10 + float(o) * 156, 50 + 13 * 19, 70, 19 }, F.panel(12.5f), juce::Colour(0xffcfd4e2));
        for (int o = 0; o < 2; ++o)
            for (int w = 0; w < 4; ++w)
            {
                auto r = waveRect(o, w);
                const bool on = V::field(v, V::kModWaveD2r + o, 6, 2) == w;
                g.setColour(on ? blue.withAlpha(0.18f) : step3);
                g.fillRoundedRectangle(r, 2.0f);
                g.setColour(on ? blue : rule);
                g.drawRoundedRectangle(r.reduced(0.5f), 2.0f, 1.0f);
                waveIcon(g, w, r, text);
            }
    }

    juce::Rectangle<float> waveRect(int op, int w) const
    {
        return { 10 + float(op) * 156 + 72 + float(w) * 19, 50 + 13 * 19 + 2, 17, 15 };
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        if (model.deep && randomRect.contains(e.position) != randomRect.contains(mouse))
            repaint();
        mouse = e.position;
        int h = -1, dh = -1;
        if (!model.deep)
        {
            for (int k = 0; k < 9; ++k)
                if (row(k).contains(e.position)) h = k;
        }
        else
        {
            for (size_t i = 0; i < rows.size(); ++i)
                if (deepRect(i).contains(e.position)) dh = int(i);
        }
        if (h != hover || dh != deepHover) { hover = h; deepHover = dh; repaint(); }
    }
    void mouseExit(const juce::MouseEvent&) override { hover = deepHover = -1; mouse = {}; repaint(); }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (tabPanel.contains(e.position)) { model.deep = false; repaint(); return; }
        if (tabDeep.contains(e.position)) { model.deep = true; repaint(); return; }
        if (model.deep && randomRect.contains(e.position))
        {
            model.proc.randomize();
            repaint();
            return;
        }
        if (!model.deep)
        {
            for (int k = 0; k < 9; ++k)
                if (row(k).contains(e.position))
                {
                    model.selected = k;
                    drag.horizontal = false;
                    drag.begin(*model.panel[size_t(k)], 4.0f);
                    if (model.changed) model.changed();
                    return;
                }
            return;
        }
        for (int o = 0; o < 2; ++o)
            for (int w = 0; w < 4; ++w)
                if (waveRect(o, w).contains(e.position))
                {
                    auto v = model.proc.currentVoice();
                    V::setField(v, V::kModWaveD2r + o, 6, 2, w);
                    model.proc.pushVoiceEdit(V::kModWaveD2r + o, v.b[V::kModWaveD2r + o]);
                    repaint();
                    return;
                }
        for (size_t i = 0; i < rows.size(); ++i)
            if (deepRect(i).contains(e.position))
            {
                deepDrag = int(i);
                const auto& r = rows[i];
                deepStart = value(r, model.proc.currentVoice());
                if (r.panel >= 0)
                {
                    drag.horizontal = true;
                    drag.begin(*model.panel[size_t(r.panel)], juce::jmax(2.0f, 80.0f / float(r.max - r.min + 1)));
                }
                return;
            }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (drag.target != nullptr)
        {
            drag.move(e);
            return;
        }
        if (deepDrag < 0)
            return;
        const auto& r = rows[size_t(deepDrag)];
        const float step = juce::jmax(2.0f, 80.0f / float(r.max - r.min + 1));
        const int x = juce::jlimit(r.min, r.max, deepStart + juce::roundToInt(float(e.getDistanceFromDragStartX()) / step));
        auto v = model.proc.currentVoice();
        if (value(r, v) == x)
            return;
        r.set(v, x);
        // every row lives in one byte of the record; send the byte that changed
        for (int b = 0; b < 32; ++b)
            if (v.b[b] != model.proc.currentVoice().b[b])
                model.proc.pushVoiceEdit(b, v.b[b]);
        repaint();
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        drag.end();
        deepDrag = -1;
    }

    Model& model;
    std::vector<DeepRow> rows;
    Drag drag;
    int hover = -1, deepHover = -1, deepDrag = -1, deepStart = 0;
    juce::Point<float> mouse;
};

// ---------------------------------------------------------------- vintage filter module
// A separate unit after the synth, drawn as its own rack strip. Everything but
// TYPE is greyed out and locked while TYPE is OFF.
struct FilterStrip : juce::Component
{
    explicit FilterStrip(Model& m) : model(m) {}

    static constexpr const char* kTypes[] = { "OFF", "MOOG", "TB-303", "SH-101", "WASP", "MS-20" };
    const juce::Rectangle<float> unit { 16, 8, 928, 48 };
    const juce::Rectangle<float> typeRect { 196, 16, 132, 32 };
    juce::Rectangle<float> modeRect(int i) const { return { 348 + float(i) * 56, 16, 54, 32 }; }
    juce::Rectangle<float> knobRect(int i) const { return { 486 + float(i) * 228, 14, 212, 36 }; }

    bool on() const { return model.fType->i() > 0; }
    Bound* knob(int i) const { return i == 0 ? model.fCut.get() : model.fRes.get(); }

    juce::String knobText(int i) const
    {
        return knob(i)->param.getText(knob(i)->param.convertTo0to1(knob(i)->value), 12);
    }

    void paint(juce::Graphics& g) override
    {
        auto& F = Fonts::get();
        g.fillAll(ground);
        // the unit: its own faceplate with two screws, like a rack module
        g.setColour(step1);
        g.fillRoundedRectangle(unit, 4.0f);
        g.setColour(rule);
        g.drawRoundedRectangle(unit.reduced(0.5f), 4.0f, 1.0f);
        for (float x : { unit.getX() + 9, unit.getRight() - 9 })
        {
            g.setColour(juce::Colour(0xff2a2f3d));
            g.fillEllipse(x - 3, unit.getCentreY() - 3, 6, 6);
            g.setColour(step1);
            g.drawLine(x - 2, unit.getCentreY(), x + 2, unit.getCentreY(), 1.0f);
        }

        // power lamp and name
        juce::Rectangle<float> lamp { 34, 29, 8, 8 };
        if (on())
        {
            g.setColour(led.withAlpha(0.35f));
            g.fillEllipse(lamp.expanded(3));
        }
        g.setColour(on() ? led : ledOff);
        g.fillEllipse(lamp);
        drawLabel(g, "VINTAGE FILTER", { 52, 14, 140, 18 }, tracked(F.panel(14, true), 0.12f), text);
        drawLabel(g, "AFTER THE SYNTH", { 52, 32, 140, 14 }, tracked(F.panelSemi(10.5f), 0.12f), textFaint);

        // TYPE: a drop-down
        {
            const bool hot = typeRect.contains(mouse) && isMouseOver();
            g.setColour(hot ? step3 : step2);
            g.fillRoundedRectangle(typeRect, 3.0f);
            g.setColour(on() ? blue : (hot ? blue : rule));
            g.drawRoundedRectangle(typeRect.reduced(0.5f), 3.0f, 1.0f);
            drawLabel(g, "TYPE", typeRect.withTrimmedLeft(10).withWidth(34), tracked(F.panelSemi(10.5f), 0.12f), textDim);
            drawLabel(g, kTypes[juce::jlimit(0, 5, model.fType->i())], typeRect.withTrimmedLeft(44).withTrimmedRight(22),
                      tracked(F.panel(15, true), 0.06f), text);
            juce::Path arrow;
            const float ax = typeRect.getRight() - 15, ay = typeRect.getCentreY();
            arrow.addTriangle(ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
            g.setColour(textDim);
            g.fillPath(arrow);
        }

        // LPF / HPF
        for (int i = 0; i < 2; ++i)
        {
            auto r = modeRect(i);
            const bool sel = model.fMode->i() == i;
            g.setColour(on() && sel ? blue.withAlpha(0.18f) : step2);
            g.fillRoundedRectangle(r, 3.0f);
            g.setColour(on() && sel ? blue : rule);
            g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);
            drawLabel(g, i == 0 ? "LPF" : "HPF", r, tracked(F.panel(14, true), 0.08f),
                      !on() ? textFaint.withAlpha(0.6f) : sel ? text : textDim, juce::Justification::centred);
        }

        // CUTOFF and RESONANCE: value plus a bar showing where in the range
        const char* names[] = { "CUTOFF", "RESONANCE" };
        for (int i = 0; i < 2; ++i)
        {
            auto r = knobRect(i);
            const bool hot = on() && (r.contains(mouse) && isMouseOver() || dragging == i);
            if (hot)
            {
                g.setColour(step2);
                g.fillRoundedRectangle(r, 3.0f);
            }
            const auto dim = on() ? textDim : textFaint.withAlpha(0.6f);
            drawLabel(g, names[i], r.withTrimmedLeft(8).withHeight(18), tracked(F.panelSemi(11), 0.12f), dim);
            drawLabel(g, knobText(i), r.withTrimmedRight(8).withHeight(18), F.panelSemi(15), on() ? text : dim,
                      juce::Justification::centredRight);
            juce::Rectangle<float> bar { r.getX() + 8, r.getBottom() - 10, r.getWidth() - 16, 4 };
            g.setColour(step3);
            g.fillRoundedRectangle(bar, 2.0f);
            const float pos = knob(i)->param.convertTo0to1(knob(i)->value);
            g.setColour(on() ? blue : juce::Colour(0xff2d3242));
            g.fillRoundedRectangle(bar.withWidth(juce::jmax(4.0f, bar.getWidth() * pos)), 2.0f);
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        mouse = e.position;
        const bool overKnob = on() && (knobRect(0).contains(mouse) || knobRect(1).contains(mouse));
        setMouseCursor(overKnob ? juce::MouseCursor::LeftRightResizeCursor
                                : typeRect.contains(mouse) || (on() && (modeRect(0).contains(mouse) || modeRect(1).contains(mouse)))
                                    ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
    void mouseExit(const juce::MouseEvent&) override { mouse = {}; repaint(); }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (typeRect.contains(e.position))
        {
            juce::PopupMenu menu;
            for (int i = 0; i < 6; ++i)
                menu.addItem(i + 1, kTypes[i], true, model.fType->i() == i);
            juce::Component::SafePointer<FilterStrip> self(this);
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(
                                   localAreaToGlobal(typeRect.toNearestInt())),
                               [self](int result)
                               {
                                   if (self != nullptr && result > 0)
                                   {
                                       self->model.fType->set(float(result - 1));
                                       self->repaint();
                                   }
                               });
            return;
        }
        if (!on())
            return;
        for (int i = 0; i < 2; ++i)
            if (modeRect(i).contains(e.position))
            {
                model.fMode->set(float(i));
                repaint();
                return;
            }
        for (int i = 0; i < 2; ++i)
            if (knobRect(i).contains(e.position))
            {
                dragging = i;
                dragStart = knob(i)->param.convertTo0to1(knob(i)->value);
                knob(i)->att.beginGesture();
                return;
            }
    }

    // drag left/right (or up/down): 200 px is the whole range, Shift for fine steps
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (dragging < 0)
            return;
        const float px = float(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY());
        const float v = juce::jlimit(0.0f, 1.0f, dragStart + px / (e.mods.isShiftDown() ? 1000.0f : 200.0f));
        auto& b = *knob(dragging);
        b.att.setValueAsPartOfGesture(b.param.convertFrom0to1(v));
        repaint();
    }
    void mouseUp(const juce::MouseEvent&) override
    {
        if (dragging >= 0)
            knob(dragging)->att.endGesture();
        dragging = -1;
        repaint();
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        for (int i = 0; on() && i < 2; ++i)
            if (knobRect(i).contains(e.position))
                knob(i)->set(knob(i)->param.convertFrom0to1(knob(i)->param.getDefaultValue()));
    }

    Model& model;
    juce::Point<float> mouse;
    int dragging = -1;
    float dragStart = 0.0f;
};

// ---------------------------------------------------------------- effects and globals
struct EffectsBar : juce::Component
{
    explicit EffectsBar(Model& m) : model(m) {}

    static constexpr int kFx = 5, kGlob = 4;
    Bound* fx(int i) const
    {
        Bound* b[] = { model.vib.get(), model.sus.get(), model.rev.get(), model.por.get(), model.sub.get() };
        return b[i];
    }
    juce::Rectangle<float> fxRect(int i) const { return { 16 + float(i) * 116, 14, 108, 52 }; }
    juce::Rectangle<float> globRect(int i) const { return { 652 + float(i) * 74, 12, 68, 56 }; }

    void paint(juce::Graphics& g) override
    {
        auto& F = Fonts::get();
        g.fillAll(ground);
        g.setColour(rule);
        g.fillRect(0.0f, 0.0f, 960.0f, 1.0f);
        const char* names[] = { "VIBRATO", "SUSTAIN", "REVERB", "PORTAMENTO", "SUB" };
        for (int i = 0; i < kFx; ++i)
        {
            auto r = fxRect(i);
            const bool on = fx(i)->value > 0.5f;
            // SUB has three states: OFF, -1 and -2 octaves
            const juce::String label = i == 4 && on ? "SUB " + juce::String(-fx(i)->i()) : juce::String(names[i]);
            g.setColour(step3);
            g.fillRoundedRectangle(r, 3.0f);
            g.setColour(on ? blue : juce::Colour(0xff2d3242));
            g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);
            juce::Rectangle<float> lamp { r.getCentreX() - 11, r.getY() + 12, 22, 5 };
            if (on)
            {
                g.setColour(led.withAlpha(0.35f));
                g.fillRoundedRectangle(lamp.expanded(3), 3.0f);
            }
            g.setColour(on ? led : ledOff);
            g.fillRoundedRectangle(lamp, 1.0f);
            drawLabel(g, label, r.withTrimmedTop(20), tracked(F.panel(14, true), 0.1f), text, juce::Justification::centred);
        }
        const juce::String labels[] = { "SUB LEVEL", "TUNE", "BEND", "VOLUME" };
        auto db = [](float x) { return (x >= 0 ? "+" : "") + juce::String(x, 1) + " dB"; };
        const int t = model.tune->i();
        const juce::String values[] = { db(model.subLevel->value),
                                        t > 0 ? "+" + juce::String(t) : juce::String(t),
                                        juce::String::fromUTF8("\xc2\xb1") + juce::String(model.bend->i()),
                                        db(model.gain->value) };
        for (int i = 0; i < kGlob; ++i)
        {
            auto r = globRect(i);
            if (i == hover)
            {
                g.setColour(step2);
                g.fillRoundedRectangle(r, 3.0f);
            }
            drawLabel(g, labels[i], r.withHeight(22), tracked(F.panelSemi(12), 0.14f), textDim, juce::Justification::centred);
            drawLabel(g, values[i], r.withTrimmedTop(22), F.panelSemi(19), text, juce::Justification::centred);
        }
    }

    Bound* glob(int i) const
    {
        Bound* b[] = { model.subLevel.get(), model.tune.get(), model.bend.get(), model.gain.get() };
        return b[i];
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        int h = -1;
        for (int i = 0; i < kGlob; ++i)
            if (globRect(i).contains(e.position)) h = i;
        if (h != hover) { hover = h; setMouseCursor(h >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); repaint(); }
    }
    void mouseExit(const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        for (int i = 0; i < kFx; ++i)
            if (fxRect(i).contains(e.position))
            {
                if (i == 4)
                    fx(i)->set(float((fx(i)->i() + 1) % 3));
                else
                    fx(i)->set(fx(i)->value > 0.5f ? 0.0f : 1.0f);
            }
        for (int i = 0; i < kGlob; ++i)
            if (globRect(i).contains(e.position))
            {
                drag.horizontal = false;
                drag.begin(*glob(i), i == 0 || i == 3 ? 3.0f : 6.0f);
            }
    }
    void mouseDrag(const juce::MouseEvent& e) override { drag.move(e); }
    void mouseUp(const juce::MouseEvent&) override { drag.end(); }

    Model& model;
    Drag drag;
    int hover = -1;
};

// ---------------------------------------------------------------- keyboard
// The rendered keyboard (assets/keyboard, made by scripts/blender/render_keyboard.py):
// one picture of all keys up, and per key a cropped render of that key pressed.
struct KeyboardView : juce::Component
{
    explicit KeyboardView(Model& m) : model(m), strip(image("keyboard.png"))
    {
        int size = 0;
        const char* data = asset("keys.json", size);
        const auto json = juce::JSON::parse(juce::String::fromUTF8(data, size));
        for (int i = 0; i < 49; ++i)
        {
            const auto k = json["keys"][juce::Identifier(juce::String(i))];
            keys[size_t(i)] = { { float(int(k["x"])), float(int(k["y"])), float(int(k["w"])), float(int(k["h"])) }, bool(k["black"]),
                                image(("key_" + pad2(i) + ".png").toRawUTF8()) };
        }
    }

    struct Key
    {
        juce::Rectangle<float> rect; // in render pixels (2x)
        bool black = false;
        juce::Image pressed;
    };

    void paint(juce::Graphics& g) override
    {
        g.drawImage(strip, getLocalBounds().toFloat());
        // white keys first: their crops overlap the black keys beside them
        for (bool black : { false, true })
            for (int i = 0; i < 49; ++i)
                if (down[size_t(i)] && keys[size_t(i)].black == black)
                    g.drawImage(keys[size_t(i)].pressed, keys[size_t(i)].rect * 0.5f);
    }

    int keyAt(juce::Point<float> p) const
    {
        const auto q = p * 2.0f;
        int found = -1;
        for (int i = 0; i < 49; ++i)
        {
            if (!keys[size_t(i)].rect.reduced(6).contains(q))
                continue;
            if (keys[size_t(i)].black)
                return i;
            found = i;
        }
        return found;
    }

    void play(int key)
    {
        if (key == playing)
            return;
        if (playing >= 0)
            model.proc.keyboardState.noteOff(1, kFirstKeyNote + playing, 0.0f);
        playing = key;
        if (key >= 0)
            model.proc.keyboardState.noteOn(1, kFirstKeyNote + key, 0.8f);
        refresh();
    }

    void mouseDown(const juce::MouseEvent& e) override { play(keyAt(e.position)); }
    void mouseDrag(const juce::MouseEvent& e) override { play(keyAt(e.position)); }
    void mouseUp(const juce::MouseEvent&) override { play(-1); }

    // shows notes from the host too
    void refresh()
    {
        std::bitset<49> now;
        for (int i = 0; i < 49; ++i)
            now[size_t(i)] = model.proc.keyboardState.isNoteOnForChannels(0xffff, kFirstKeyNote + i);
        if (now != down)
        {
            down = now;
            repaint();
        }
    }

    Model& model;
    juce::Image strip;
    std::array<Key, 49> keys;
    std::bitset<49> down;
    int playing = -1;
};

// ---------------------------------------------------------------- dialogs
// Save, rename and delete in the panel's type
struct DialogLook : juce::LookAndFeel_V4
{
    juce::Font getAlertWindowTitleFont() override { return tracked(Fonts::get().panel(18, true), 0.08f); }
    juce::Font getAlertWindowMessageFont() override { return Fonts::get().body(14); }
    juce::Font getAlertWindowFont() override { return Fonts::get().panelSemi(13); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return tracked(Fonts::get().panelSemi(14), 0.08f); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return Fonts::get().panel(15); }
    juce::Font getPopupMenuFont() override { return Fonts::get().panel(15); }
    juce::Font getLabelFont(juce::Label&) override { return Fonts::get().panelSemi(13); }
};
} // namespace

// ---------------------------------------------------------------- the whole window
struct PluginEditor::Content : juce::Component
{
    explicit Content(PluginProcessor& p) : model(p), top(model), chart(model), synth(model), effects(model), filter(model), keyboard(model)
    {
        model.changed = [this] { top.repaint(); chart.repaint(); synth.repaint(); effects.repaint(); filter.repaint(); };
        model.tab = juce::jlimit(0, PluginProcessor::kNumBanks - 1, model.bank());
        model.proc.userBank.reload();
        // dialogs (save, rename, delete) in the panel's colours and type
        lookAndFeel.setColourScheme({ step2, ground, step1, rule, text, blue, juce::Colours::white, blue, text });
        setLookAndFeel(&lookAndFeel);
        for (juce::Component* c : { (juce::Component*) &top, (juce::Component*) &chart, (juce::Component*) &synth,
                                    (juce::Component*) &effects, (juce::Component*) &filter, (juce::Component*) &keyboard })
            addAndMakeVisible(c);
        top.setBounds(0, 0, 960, 92);
        chart.setBounds(16, 108, 588, 400);
        synth.setBounds(620, 108, 324, 400);
        effects.setBounds(0, 520, 960, 80);
        filter.setBounds(0, 600, 960, 64);
        keyboard.setBounds(0, 664, 960, 163);
        setSize(kWidth, kHeight);

        top.onLogo = [this](juce::Rectangle<int> area) { showAboutMenu(area); };
        top.onUpdate = [this] { updates->downloadPage().launchInDefaultBrowser(); };
        startUpdateCheck();
    }

    // Once a day at most, for all Lloyd Stellar plug-ins together; see
    // github.com/lloydstellar/update-check. Not in the tools (no host, no message loop).
    void startUpdateCheck()
    {
        top.update = {};
        top.repaint();
        updates = std::make_unique<lloydstellar::UpdateCheck>("thrift-store-fm", JucePlugin_VersionString);
        if (model.proc.wrapperType != juce::AudioProcessor::wrapperType_Undefined)
            updates->start([this](const juce::String& v)
                           {
                               top.update = v;
                               top.repaint();
                           });
    }

    // the logo: version, the update setting and the website
    void showAboutMenu(juce::Rectangle<int> area)
    {
        juce::PopupMenu menu;
        menu.addSectionHeader(juce::String("Thrift Store FM ") + JucePlugin_VersionString);
        if (top.update.isNotEmpty())
            menu.addItem("Download version " + top.update, [this] { updates->downloadPage().launchInDefaultBrowser(); });
        menu.addItem("Check for updates", true, lloydstellar::UpdateCheck::isEnabled(),
                     [this]
                     {
                         lloydstellar::UpdateCheck::setEnabled(! lloydstellar::UpdateCheck::isEnabled());
                         startUpdateCheck();
                     });
        menu.addItem("Open lloydstellar.nl", [] { juce::URL("https://lloydstellar.nl/plugins.html").launchInDefaultBrowser(); });
        // the menu closes when the editor goes, so its items can use this
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&top).withTargetScreenArea(area));
    }

    ~Content() override { setLookAndFeel(nullptr); }

    void paint(juce::Graphics& g) override { g.fillAll(step1); }

    DialogLook lookAndFeel;
    Model model;
    TopBar top;
    VoiceChart chart;
    SynthPanel synth;
    EffectsBar effects;
    FilterStrip filter;
    KeyboardView keyboard;
    std::unique_ptr<lloydstellar::UpdateCheck> updates; // after top: its callback uses top
    pss::VoiceRecord lastVoice {};
    int lastBankVersion = -1;
};

PluginEditor::PluginEditor(PluginProcessor& p)
    : AudioProcessorEditor(p), content_(std::make_unique<Content>(p))
{
    addAndMakeVisible(*content_);
    setResizable(true, true);
    setResizeLimits(kWidth * 3 / 4, kHeight * 3 / 4, kWidth * 2, kHeight * 2);
    getConstrainer()->setFixedAspectRatio(double(kWidth) / double(kHeight));
    setSize(kWidth, kHeight);
    startTimerHz(30);
}

PluginEditor::~PluginEditor() = default;

void PluginEditor::showUpdate(const juce::String& version)
{
    content_->top.update = version;
    content_->top.repaint();
}

void PluginEditor::paint(juce::Graphics& g)
{
    g.fillAll(theme::ground);
}

void PluginEditor::resized()
{
    content_->setTransform(juce::AffineTransform::scale(float(getWidth()) / float(kWidth)));
}

void PluginEditor::timerCallback()
{
    content_->keyboard.refresh();
    if (const int version = content_->model.proc.userBank.version(); version != content_->lastBankVersion)
    {
        content_->lastBankVersion = version;
        content_->chart.repaint();
    }
    // repaint the synth section when the voice record changed (deep edit, envelopes)
    const auto v = content_->model.proc.currentVoice();
    if (std::memcmp(v.b, content_->lastVoice.b, sizeof(v.b)) != 0)
    {
        content_->lastVoice = v;
        content_->synth.repaint();
    }
}
