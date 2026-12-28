#ifndef SCAB_FLTK_THEME_H
#define SCAB_FLTK_THEME_H

#include <FL/Fl_Button.H>
#include <FL/Fl_Input.H>

namespace scab_theme {
enum class Preset { Clear, Graphite, Paper, Classic };
struct Palette {
    Fl_Color background, surface, text, muted, border, accent, on_accent, hover, selection, button;
    int radius, control_height, font_size;
};
const Palette& palette();
Preset current();
// Owns the FLTK palette and box definitions, without changing application state.
void activate(Preset preset);
void apply(Fl_Widget& widget);
void focus_frame(const Fl_Widget& widget);

class Button : public Fl_Button {
    bool hovered_ = false;
    bool primary_ = false;
public:
    Button(int x, int y, int w, int h, const char* label, bool primary = false)
        : Fl_Button(x,y,w,h,label), primary_(primary) {}
    bool primary() const { return primary_; }
    void draw() override;
    int handle(int event) override;
};
class Input : public Fl_Input {
public:
    using Fl_Input::Fl_Input;
    void draw() override;
    int handle(int event) override;
};
}
#endif
