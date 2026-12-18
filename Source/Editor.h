#pragma once
#include "Processor.h"
#include "Library.h"
#include "UiStyle.h"

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui::font (14); }
    juce::Font getPopupMenuFont() override { return ui::font (15); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void fillTextEditorBackground (juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;
};

// A button drawn as a small picture
struct Icon : juce::Button
{
    enum Kind { dice, lock, cross, reset, undo } kind;
    juce::Colour tint { ui::dim };
    Icon (Kind, const juce::String& tip);
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

struct Row : juce::Component     // name, number, reset, dice, track
{
    Row (Processor&, int param, juce::Colour);
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::String label() const, number() const;
    Processor& p; int param; juce::Slider slider; Icon die { Icon::dice, "Pick a random value" }, back { Icon::reset, "Put this back to normal" };
    juce::AudioProcessorValueTreeState::SliderAttachment link;
};

class Editor;
struct SlotCard : juce::Component
{
    SlotCard (Editor&, int slot);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void refresh();
    Editor& ed; int slot; bool dragOver = false;
    Icon die, lock, cross, back, undo; juce::OwnedArray<Row> rows; juce::Path wave; juce::Rectangle<int> waveBox;
};

// The EQ curve of the chosen slot. Drag the dots
struct EqGraph : juce::Component, juce::SettableTooltipClient
{
    explicit EqGraph (Editor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); } void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::Point<float> dot (int band) const; int nearest (juce::Point<float>) const; float xOf (double hz) const, yOf (double db) const;
    Editor& ed; int hover = -1, held = -1;
};

struct Detail : juce::Component     // EQ and playing options for the chosen slot
{
    explicit Detail (Editor&); void paint (juce::Graphics&) override; void resized() override; void refresh();
    Editor& ed; EqGraph eq; Icon die, back; juce::TextButton oneShot { "One shot" }, loop { "Loop" }, mono { "Mono" }, make { "Make from kick" }; juce::ComboBox beats;
};

// The groups that shape when and how the rumble plays, with pictures that follow the controls
struct Shaper : juce::Component
{
    explicit Shaper (Editor&); void paint (juce::Graphics&) override; void resized() override;
    void resetGroup (int); void live();
    struct Group { const char* title; juce::OwnedArray<Row> rows; std::unique_ptr<Icon> back; juce::Rectangle<int> box, graph; };
    Editor& ed; Group groups[4]; juce::ComboBox pick[3]; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> links[3];
    float seenAge = 99, seenComp = 0;
};

struct Beat : juce::Component     // one beat: the kick with the rumble ducking around it
{
    explicit Beat (Processor& q) : p (q) {}
    void update(); void paint (juce::Graphics&) override;
    Processor& p; std::vector<float> kick, rum; float flash = 0;
};

// Only takes the keyboard when clicked, so Ableton keeps the space bar and shortcuts
struct SearchBox : juce::TextEditor
{
    SearchBox() { setWantsKeyboardFocus (false); }
    void mouseDown (const juce::MouseEvent& e) override { setWantsKeyboardFocus (true); grabKeyboardFocus(); juce::TextEditor::mouseDown (e); }
    void focusLost (FocusChangeType t) override { juce::TextEditor::focusLost (t); setWantsKeyboardFocus (false); }
};

struct Browser : juce::Component, juce::ListBoxModel
{
    explicit Browser (Editor&);
    void paint (juce::Graphics&) override; void resized() override;
    void filter();
    int getNumRows() override { return (int) shown.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked (int, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked (int, const juce::MouseEvent&) override;
    juce::String getTooltipForRow (int) override;
    Editor& ed; juce::TextButton folder { "Add folder" }, manage { "Folders" }, only { "" }, filters { "Filters" };
    SearchBox search; juce::ListBox list { {}, this };
    std::shared_ptr<const std::vector<Library::Item>> items; std::vector<int> shown; bool all = false;
};

struct DragClip : juce::Component, juce::SettableTooltipClient    // drag the pattern into Ableton as a MIDI clip
{
    explicit DragClip (Processor& q) : p (q) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTooltip ("Drag this onto the track in Ableton to make a MIDI clip"); }
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { busy = false; }
    static juce::File write (int pattern);
    Processor& p; bool busy = false;
};

struct Guide : juce::Component
{
    Guide(); void paint (juce::Graphics&) override; void resized() override; void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
    juce::TextButton ok { "Got it" }, support { "Support on Buy Me a Coffee" };
};

struct Filters : juce::Component     // words that decide what counts as a kick, a layer or a rumble
{
    explicit Filters (Library&); void paint (juce::Graphics&) override; void resized() override; void open();
    Library& lib; SearchBox box[numKinds][2]; juce::TextButton ok { "Save" }, cancel { "Cancel" }, normal { "Back to normal" }, unban { "" };
};

class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer,
               private juce::ChangeListener, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragMove (const juce::StringArray&, int, int) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void choose (int slot); bool load (int slot, const juce::String& path); void say (const juce::String&);
    void randomSample (int slot, bool keepHistory); void randomEq (int slot); void randomAll();
    void chooseFolder(); void keyMenu(); void analyse (const juce::File&); void layoutCards();
    static juce::Colour colour (int slot);

    static constexpr int W = 1240, H = 836;
    Processor& p; juce::SharedResourcePointer<Library> library; juce::Random rnd; int chosen = kickSlot;
    bool locked[numSlots] {};
    struct Canvas : juce::Component { Editor& e; explicit Canvas (Editor& x) : e (x) {} void paint (juce::Graphics&) override; } canvas { *this };
    juce::OwnedArray<SlotCard> cards; Browser browser; Detail detail; Shaper shaper; Beat beat; DragClip clip; Guide guide; Filters filters;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    int slotAt (int x, int y) const;
    Look look; juce::TextButton play { "Play" }, all { "Randomise all" }, undo { "Undo" }, help { "Guide" }, find { "Find key" }, add { "+" }, allMono { "Mono" }, split { "Rumble out" }; juce::ComboBox key, presets, patterns;
    juce::OwnedArray<Row> master; juce::TooltipWindow tips { this, 500 };
    juce::AudioProcessorValueTreeState::ComboBoxAttachment keyLink; juce::AudioProcessorValueTreeState::ButtonAttachment splitLink;
    std::unique_ptr<juce::FileChooser> chooser; juce::String message; int messageFor = 0, lastHits = 0; float level = 0; std::vector<float> seen; bool sized = false;
};
