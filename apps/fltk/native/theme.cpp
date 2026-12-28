#include "theme.h"
#include <FL/Fl.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input_.H>
#include <FL/Fl_Menu_.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>
#include <algorithm>

namespace scab_theme {
namespace {
Fl_Color rgb(unsigned hex) {
    return fl_rgb_color(static_cast<uchar>(hex>>16),static_cast<uchar>(hex>>8),static_cast<uchar>(hex));
}
const Palette palettes[] = {
    {rgb(0xf0f3f7),rgb(0xffffff),rgb(0x243042),rgb(0x657083),rgb(0xc9d1dc),rgb(0x285cce),rgb(0xffffff),rgb(0xe2e9f4),rgb(0xdbe6fb),rgb(0xf8fafd),4,32,13},
    {rgb(0x20252b),rgb(0x272d35),rgb(0xe7edf5),rgb(0xacb6c5),rgb(0x4b5665),rgb(0x91c2ff),rgb(0x13263e),rgb(0x364352),rgb(0x435d7c),rgb(0x303843),4,32,13},
    {rgb(0xefebdf),rgb(0xfaf7ee),rgb(0x37382e),rgb(0x6e705e),rgb(0xbfbda9),rgb(0x606e39),rgb(0xffffff),rgb(0xe3e3cf),rgb(0xdce2c5),rgb(0xf5f2e7),2,34,13},
    {rgb(0xd8d8d8),rgb(0xffffff),rgb(0x1d1d1d),rgb(0x535353),rgb(0x858585),rgb(0x244992),rgb(0xffffff),rgb(0xc3cce0),rgb(0xd7e2fa),rgb(0xd8d8d8),0,28,12},
};
Preset active = Preset::Clear;
constexpr auto field_box = static_cast<Fl_Boxtype>(FL_FREE_BOXTYPE);
constexpr auto editor_box = static_cast<Fl_Boxtype>(FL_FREE_BOXTYPE+1);
constexpr auto popup_box = static_cast<Fl_Boxtype>(FL_FREE_BOXTYPE+2);
constexpr auto thumb_box = static_cast<Fl_Boxtype>(FL_FREE_BOXTYPE+3);

void frame(int x,int y,int w,int h,Fl_Color fill,int radius) {
    if (w<=0 || h<=0) return;
    fl_color(palette().background); fl_rectf(x,y,w,h);
    fl_color(fill); fl_rounded_rectf(x,y,w,h,radius);
    fl_color(palette().border); fl_rounded_rect(x,y,w,h,radius);
}
void field(int x,int y,int w,int h,Fl_Color fill) { frame(x,y,w,h,fill,palette().radius); }
void popup(int x,int y,int w,int h,Fl_Color fill) { frame(x,y,w,h,fill,palette().radius); }
void thumb(int x,int y,int w,int h,Fl_Color fill) {
    fl_color(palette().background);fl_rectf(x,y,w,h);
    fl_color(fill);fl_rounded_rectf(x+2,y+2,std::max(w-4,1),std::max(h-4,1),palette().radius);
}
void initialize() {
    static bool initialized=false;
    if(initialized) return;
    Fl::scheme("base");
    Fl::set_boxtype(field_box,field,8,5,16,10);
    Fl::set_boxtype(editor_box,field,12,10,24,20);
    Fl::set_boxtype(popup_box,popup,3,3,6,6);
    Fl::set_boxtype(thumb_box,thumb,2,2,4,4);
    initialized=true;
}
void set_global(Fl_Color role,Fl_Color color) {
    uchar r,g,b;Fl::get_color(color,r,g,b);Fl::set_color(role,r,g,b);
}
void menu_style(Fl_Menu_& menu) {
    const auto& p=palette();
    menu.textfont(FL_HELVETICA);menu.textsize(p.font_size);menu.textcolor(p.text);
    menu.selection_color(p.accent);
    menu.menu_box(active==Preset::Classic?FL_UP_BOX:popup_box);
    menu.down_box(FL_FLAT_BOX);
    auto* items=const_cast<Fl_Menu_Item*>(menu.menu());
    for(int i=0;items && i<menu.size();++i) if(items[i].label()) {
        items[i].labelcolor(p.text);items[i].labelfont(FL_HELVETICA);items[i].labelsize(p.font_size);
    }
}
}
const Palette& palette() { return palettes[static_cast<int>(active)]; }
Preset current() { return active; }
void activate(Preset preset) {
    initialize();active=preset;
    const auto& p=palette();
    uchar r,g,b;Fl::get_color(p.background,r,g,b);Fl::background(r,g,b);
    set_global(FL_BACKGROUND2_COLOR,p.surface);
    set_global(FL_FOREGROUND_COLOR,p.text);
    set_global(FL_INACTIVE_COLOR,p.muted);
    set_global(FL_SELECTION_COLOR,p.accent);
}
void apply(Fl_Widget& w) {
    const auto& p=palette();
    w.color(p.background);w.labelcolor(p.text);w.selection_color(p.accent);
    w.labelfont(FL_HELVETICA);w.labelsize(p.font_size);
    if(auto* text=dynamic_cast<Fl_Text_Display*>(&w)) {
        text->color(p.surface);text->textcolor(p.text);text->textfont(FL_COURIER);text->textsize(16);
        text->cursor_color(p.accent);text->selection_color(p.selection);
        text->box(active==Preset::Classic?FL_DOWN_BOX:editor_box);
    } else if(auto* input=dynamic_cast<Fl_Input_*>(&w)) {
        input->color(p.surface);input->textcolor(p.text);input->textfont(FL_HELVETICA);
        input->textsize(p.font_size);input->cursor_color(p.accent);input->selection_color(p.selection);
        input->box(active==Preset::Classic?FL_DOWN_BOX:field_box);
    } else if(auto* scroll=dynamic_cast<Fl_Scrollbar*>(&w)) {
        scroll->box(FL_FLAT_BOX);scroll->selection_color(p.border);
        scroll->slider(active==Preset::Classic?FL_UP_BOX:thumb_box);
    } else if(auto* button=dynamic_cast<Button*>(&w)) {
        button->box(active==Preset::Classic?FL_UP_BOX:field_box);
        button->color(button->primary()?p.accent:p.button);
        button->labelcolor(button->primary()?p.on_accent:p.text);
        if(button->primary()) button->labelfont(FL_HELVETICA_BOLD);
    } else if(auto* check=dynamic_cast<Fl_Check_Button*>(&w)) {
        check->box(FL_NO_BOX);check->down_box(FL_DOWN_BOX);check->selection_color(p.accent);
    }
    if(auto* menu=dynamic_cast<Fl_Menu_*>(&w)) {
        menu_style(*menu);
        if(dynamic_cast<Fl_Choice*>(menu)) {
            menu->color(p.surface);menu->box(active==Preset::Classic?FL_DOWN_BOX:field_box);
        } else menu->box(FL_FLAT_BOX);
    }
    if(auto* group=dynamic_cast<Fl_Group*>(&w)) {
        for(int i=0;i<group->children();++i) apply(*group->child(i));
    }
    w.redraw();
}
void focus_frame(const Fl_Widget& widget) {
    if(Fl::focus()!=&widget || !Fl::visible_focus()) return;
    fl_color(palette().accent);fl_line_style(FL_SOLID,2);
    fl_rounded_rect(widget.x()+2,widget.y()+2,std::max(widget.w()-4,1),std::max(widget.h()-4,1),std::max(palette().radius-1,0));
    fl_line_style(0);
}
void Button::draw() {
    const auto& p=palette();
    Fl_Color fill=primary_?p.accent:p.button;
    if(value()) fill=primary_?fl_color_average(p.accent,p.on_accent,.85f):p.selection;
    else if(hovered_) fill=primary_?fl_color_average(p.accent,p.on_accent,.92f):p.hover;
    if(!active_r()) fill=fl_inactive(fill);
    if(current()==Preset::Classic) draw_box(value()?FL_DOWN_BOX:FL_UP_BOX,fill);
    else frame(x(),y(),w(),h(),fill,p.radius);
    draw_label(x()+8,y(),std::max(w()-16,1),h(),FL_ALIGN_CENTER|FL_ALIGN_INSIDE);
    focus_frame(*this);
}
int Button::handle(int event) {
    if(event==FL_KEYDOWN && Fl::focus()==this && active_r() &&
       (Fl::event_key()==FL_Enter || Fl::event_key()==FL_KP_Enter) &&
       !(Fl::event_state()&(FL_CTRL|FL_ALT|FL_META))) {
        do_callback(FL_REASON_RELEASED);return 1;
    }
    const int result=Fl_Button::handle(event);
    if(event==FL_ENTER || event==FL_LEAVE) {hovered_=event==FL_ENTER;redraw();return 1;}
    if(event==FL_FOCUS || event==FL_UNFOCUS) redraw();
    return result;
}
void Input::draw() {Fl_Input::draw();focus_frame(*this);}
int Input::handle(int event) {
    const int result=Fl_Input::handle(event);
    if(event==FL_FOCUS || event==FL_UNFOCUS) redraw();
    return result;
}
}
