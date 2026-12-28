#include "bridge.h"
#include "theme.h"
#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Editor.H>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <string>

namespace {
// Events: insert, backspace, delete, selection, command, search, encoding, EOL,
// horizontal navigation, absolute caret navigation. All positions are UTF-8 bytes.
struct Event {
 int kind = 0;
 std::array<uint64_t,4> args{};
 std::string text, extra;
};
struct App;
struct Dialog;
class Editor final : public Fl_Text_Editor {
public:
 std::deque<Event>& events;
 Editor(int x,int y,int w,int h,std::deque<Event>& q):Fl_Text_Editor(x,y,w,h),events(q){}
 struct View { int first, x; };
 View view() const { return {mFirstChar,mHorizOffset}; }
 void restore_view(View v) {
  display_insert_position_hint=0;
  recalc_display();
  scroll(count_lines(0,std::min(v.first,buffer()->length()),true)+1,v.x);
 }
 void draw() override {Fl_Text_Editor::draw();scab_theme::focus_frame(*this);}
 Event event(int kind) {
  Event e; e.kind=kind;
  int start=insert_position(),end=start;
  if(!buffer()->selection_position(&start,&end))start=end=insert_position();
  e.args[1]=static_cast<uint64_t>(insert_position());
  e.args[0]=static_cast<uint64_t>(insert_position()==start ? end : start);
  e.args[3]=(Fl::event_state(FL_SHIFT)?1u:0u) | (Fl::event_state(FL_CTRL|FL_ALT|FL_META)?2u:0u);
  return e;
 }
 int handle(int what) override {
  if(what==FL_KEYDOWN || what==FL_SHORTCUT) {
   const int key=Fl::event_key();
   const bool command=(Fl::event_state(FL_COMMAND)!=0);
   if(command) {
    int id=0;
    switch(key) {
     case 'n':id=1;break; case 'o':id=2;break;
     case 's':id=Fl::event_state(FL_SHIFT)?4:3;break;
     case 'q':id=5;break; case 'z':id=Fl::event_state(FL_SHIFT)?7:6;break;
     case 'y':id=7;break; case 'x':id=8;break; case 'c':id=9;break;
     case 'v':id=10;break; case 'a':id=11;break; case 'f':id=12;break;
     case 'h':id=14;break;
    }
    if(id) { auto e=event(5);e.args[2]=id;events.push_back(std::move(e));return 1; }
   }
   if(key==FL_F+3) { auto e=event(5);e.args[2]=13;events.push_back(std::move(e));return 1; }
   if(key==FL_BackSpace || key==FL_Delete) { events.push_back(event(key==FL_BackSpace?2:3));return 1; }
   if(key==FL_Enter || key==FL_KP_Enter || key==FL_Tab) {
    auto e=event(1);e.text=key==FL_Tab?"\t":"\n";events.push_back(std::move(e));return 1;
   }
   if(key==FL_Left || key==FL_Right) {
    auto e=event(9);e.args[2]=key==FL_Right?1:0;events.push_back(std::move(e));return 1;
   }
   if(command && (key==FL_Home || key==FL_End)) {
    auto e=event(10);e.args[1]=key==FL_End?buffer()->length():0;
    if(!Fl::event_state(FL_SHIFT))e.args[0]=e.args[1];events.push_back(std::move(e));return 1;
   }
   if(key==FL_Up || key==FL_Down || key==FL_Home || key==FL_End || key==FL_Page_Up || key==FL_Page_Down) {
    const int result=Fl_Text_Editor::handle(what);events.push_back(event(4));return result;
   }
   int deleted=0;
   if(Fl::compose(deleted) && Fl::event_length()>0) {
    auto e=event(1);
    if(deleted>0 && e.args[0]==e.args[1]) e.args[0]=e.args[1]>static_cast<uint64_t>(deleted)?e.args[1]-deleted:0;
    e.text.assign(Fl::event_text(),Fl::event_length());events.push_back(std::move(e));return 1;
   }
   return 0;
  }
  if(what==FL_PASTE) { auto e=event(1);e.text.assign(Fl::event_text(),Fl::event_length());events.push_back(std::move(e));return 1; }
  if(what==FL_DND_ENTER || what==FL_DND_DRAG || what==FL_DND_RELEASE)return 0;
  const int handled=Fl_Text_Editor::handle(what);
  if(what==FL_PUSH || what==FL_DRAG || what==FL_RELEASE)events.push_back(event(4));
  return handled;
 }
};

struct Search {
 Fl_Double_Window window{530,186,"Find / Replace"};
 scab_theme::Input query{120,16,388,28,"Find:"};
 scab_theme::Input replacement{120,54,388,28,"Replace:"};
 Fl_Check_Button sensitive{120,91,290,24,"Match case"};
 scab_theme::Button next{16,139,155,30,"Find Next",true};
 scab_theme::Button one{181,139,155,30,"Replace"};
 scab_theme::Button all{346,139,164,30,"Replace All"};
 bool replacing=true;
 std::deque<Event>& events;
 Search(std::deque<Event>& q):events(q) {
  window.end();
  next.callback([](Fl_Widget*,void* p){static_cast<Search*>(p)->send(0);},this);
  one.callback([](Fl_Widget*,void* p){static_cast<Search*>(p)->send(1);},this);
  all.callback([](Fl_Widget*,void* p){static_cast<Search*>(p)->send(2);},this);
 }
 void apply_theme() {
  scab_theme::apply(window);
  const int h=scab_theme::palette().control_height;
  const int width=560, checkbox_y=20+h+14+(replacing?h+12:0);
  const int buttons_y=checkbox_y+40;
  window.resize(window.x(),window.y(),width,buttons_y+h+20);
  query.resize(120,20,width-140,h);
  replacement.resize(120,32+h,width-140,h);
  sensitive.resize(120,checkbox_y,width-140,24);
  const int bw=(width-52)/3;
  next.resize(replacing?16:width-16-bw,buttons_y,bw,h);
  one.resize(26+bw,buttons_y,bw,h);all.resize(36+2*bw,buttons_y,bw,h);
  if(replacing){replacement.show();one.show();all.show();}
  else{replacement.hide();one.hide();all.hide();}
  window.init_sizes();window.redraw();
 }
 void send(int op) { Event e;e.kind=6;e.args[2]=op;e.args[3]=sensitive.value()?1:0;e.text=query.value();e.extra=replacement.value();events.push_back(std::move(e)); }
};
struct App {
 std::deque<Event> events;
 Event current;
 std::string response;
 bool wrapped = true;
 Fl_Text_Buffer buffer;
 Fl_Double_Window window{920,640,"Untitled — Scab / FLTK"};
 Fl_Menu_Bar menu{0,0,920,30};
 Editor editor{8,38,904,558,events};
 Fl_Box status{12,606,896,26,""};
 std::unique_ptr<Search> search;
 Dialog* active_dialog=nullptr;
 scab_theme::Preset theme=scab_theme::Preset::Clear;
 void set_theme(scab_theme::Preset preset);
 App() {
  window.xclass("scab-fltk");window.size_range(480,320);window.resizable(editor);
  editor.buffer(&buffer);buffer.canUndo(0);buffer.tab_distance(4);
  editor.textfont(FL_COURIER);editor.textsize(16);editor.wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS,0);
  status.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);status.labelsize(12);
  const char* names[]={"File/New","File/Open...","File/Save","File/Save As...","File/Exit",
   "Edit/Undo","Edit/Redo","Edit/Cut","Edit/Copy","Edit/Paste",
   "Edit/Select All","Edit/Find...","Edit/Find Next","Edit/Replace...","View/Soft Wrap"};
  const int shortcuts[]={FL_COMMAND+'n',FL_COMMAND+'o',FL_COMMAND+'s',FL_COMMAND+FL_SHIFT+'s',FL_COMMAND+'q',
   FL_COMMAND+'z',FL_COMMAND+'y',FL_COMMAND+'x',FL_COMMAND+'c',FL_COMMAND+'v',FL_COMMAND+'a',FL_COMMAND+'f',FL_F+3,FL_COMMAND+'h',0};
  for(int i=0;i<15;++i)menu.add(names[i],shortcuts[i],[](Fl_Widget* w,void*){
   auto* m=static_cast<Fl_Menu_Bar*>(w);auto* a=static_cast<App*>(m->user_data());
   auto e=a->editor.event(5);e.args[2]=reinterpret_cast<uintptr_t>(m->mvalue()->user_data());a->events.push_back(std::move(e));
  },reinterpret_cast<void*>(static_cast<uintptr_t>(i+1)),i==14?FL_MENU_TOGGLE|FL_MENU_VALUE:0);
  const char* enc[]={"File/Encoding/UTF-8","File/Encoding/UTF-8 with BOM","File/Encoding/UTF-16 LE","File/Encoding/UTF-16 BE","File/Encoding/Windows-1252"};
  for(int i=0;i<5;++i)menu.add(enc[i],0,[](Fl_Widget* w,void*){
   auto* m=static_cast<Fl_Menu_Bar*>(w);auto* a=static_cast<App*>(m->user_data());auto e=a->editor.event(7);
   e.args[2]=reinterpret_cast<uintptr_t>(m->mvalue()->user_data());a->events.push_back(std::move(e));
  },reinterpret_cast<void*>(static_cast<uintptr_t>(i)));
  const char* eols[]={"File/Line Endings/CRLF","File/Line Endings/LF","File/Line Endings/CR"};
  for(int i=0;i<3;++i)menu.add(eols[i],0,[](Fl_Widget* w,void*){
   auto* m=static_cast<Fl_Menu_Bar*>(w);auto* a=static_cast<App*>(m->user_data());auto e=a->editor.event(8);
   e.args[2]=reinterpret_cast<uintptr_t>(m->mvalue()->user_data());a->events.push_back(std::move(e));
  },reinterpret_cast<void*>(static_cast<uintptr_t>(i)));
  const char* themes[]={"View/Theme/Clear","View/Theme/Graphite","View/Theme/Paper","View/Theme/Classic"};
  for(int i=0;i<4;++i)menu.add(themes[i],0,[](Fl_Widget* w,void*){
   auto* m=static_cast<Fl_Menu_Bar*>(w);auto* a=static_cast<App*>(m->user_data());
   a->set_theme(static_cast<scab_theme::Preset>(reinterpret_cast<uintptr_t>(m->mvalue()->user_data())));
  },reinterpret_cast<void*>(static_cast<uintptr_t>(i)),FL_MENU_RADIO|(i==0?FL_MENU_VALUE:0));
  menu.user_data(this);
  window.callback([](Fl_Widget*,void* p){auto* a=static_cast<App*>(p);auto e=a->editor.event(5);e.args[2]=5;a->events.push_back(std::move(e));},this);
  window.end();
  set_theme(scab_theme::Preset::Clear);
 }
 ~App(){if(search)search->window.hide();editor.buffer(nullptr);}
};

// Application-owned dialogs share the active palette; native OS pickers do not.
struct Dialog {
 enum class Kind { Unsaved, Newlines, Encoding, Error };
 Fl_Double_Window window{560,200};
 Fl_Box message{20,20,520,80};
 Fl_Choice encoding{120,84,420,32,"Encoding:"};
 scab_theme::Button discard{20,144,130,32,"Discard"};
 scab_theme::Button cancel{268,144,130,32,"Cancel"};
 scab_theme::Button confirm{410,144,130,32,"Save",true};
 Kind kind;
 int result=0;
 Dialog(Kind k,const char* title,const char* text):kind(k) {
  window.copy_label(title);message.copy_label(text);
  message.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
  encoding.add("UTF-8|UTF-16 LE|UTF-16 BE|Windows-1252");encoding.value(3);
  window.end();window.set_modal();
  discard.callback([](Fl_Widget*,void* p){auto* d=static_cast<Dialog*>(p);d->result=1;d->window.hide();},this);
  cancel.callback([](Fl_Widget*,void* p){static_cast<Dialog*>(p)->window.hide();},this);
  confirm.callback([](Fl_Widget*,void* p){auto* d=static_cast<Dialog*>(p);
   d->result=d->kind==Kind::Encoding?d->encoding.value()+1:d->kind==Kind::Unsaved?2:1;d->window.hide();},this);
  if(kind!=Kind::Unsaved)discard.hide();
  if(kind!=Kind::Encoding)encoding.hide();
  if(kind==Kind::Newlines)confirm.copy_label("Normalize");
  if(kind==Kind::Encoding)confirm.copy_label("Open");
  if(kind==Kind::Error){confirm.copy_label("Close");cancel.hide();}
  apply_theme();
 }
 void apply_theme() {
  scab_theme::apply(window);
  const int h=scab_theme::palette().control_height;
  const int buttons_y=kind==Kind::Encoding?138:124;
  window.resize(window.x(),window.y(),560,buttons_y+h+20);
  message.resize(20,20,520,kind==Kind::Encoding?50:80);
  message.labelsize(14);
  encoding.resize(120,84,420,h);
  discard.resize(20,buttons_y,130,h);cancel.resize(268,buttons_y,130,h);
  confirm.resize(410,buttons_y,130,h);
  window.init_sizes();window.redraw();
 }
};

void App::set_theme(scab_theme::Preset preset) {
 const auto view=editor.view();
 theme=preset;scab_theme::activate(preset);scab_theme::apply(window);
 const auto& p=scab_theme::palette();
 const int margin=12, mh=p.control_height;
 menu.resize(0,0,window.w(),mh);
 editor.resize(margin,mh+margin,window.w()-2*margin,window.h()-mh-50);
 status.resize(margin,window.h()-28,window.w()-2*margin,24);
 status.labelcolor(p.muted);status.labelsize(12);
 window.init_sizes();editor.restore_view(view);
 if(search)search->apply_theme();
 if(active_dialog)active_dialog->apply_theme();
 const char* paths[]={"View/Theme/Clear","View/Theme/Graphite","View/Theme/Paper","View/Theme/Classic"};
 if(auto* item=const_cast<Fl_Menu_Item*>(menu.find_item(paths[static_cast<int>(preset)])))item->setonly();
 Fl::redraw();
}

int run_dialog(App& a,Dialog& d) {
 auto* previous=a.active_dialog;a.active_dialog=&d;
 d.window.show();
 if(d.kind!=Dialog::Kind::Error)d.cancel.take_focus();else d.confirm.take_focus();
 while(d.window.shown())Fl::wait();
 a.active_dialog=previous;return d.result;
}
App* app(uint64_t h){return reinterpret_cast<App*>(static_cast<uintptr_t>(h));}
std::string string(const uint8_t* p,uint64_t n){return n?std::string(reinterpret_cast<const char*>(p),static_cast<size_t>(n)):std::string();}
}
extern "C" {
uint64_t scab_fltk_open(void){try{scab_theme::activate(scab_theme::Preset::Clear);auto a=std::make_unique<App>();a->window.show();a->editor.take_focus();return reinterpret_cast<uintptr_t>(a.release());}catch(...){return 0;}}
int32_t scab_fltk_next(uint64_t h){auto& a=*app(h);for(;;){if(!a.events.empty()){a.current=std::move(a.events.front());a.events.pop_front();return a.current.kind;}if(!a.window.shown())return 0;Fl::wait();}}
uint64_t scab_fltk_arg(uint64_t h,uint64_t i){return i<4?app(h)->current.args[i]:0;}
uint64_t scab_fltk_text_len(uint64_t h,uint64_t which){auto& a=*app(h);return(which==2?a.response:which==1?a.current.extra:a.current.text).size();}
uint64_t scab_fltk_text(uint64_t h,uint64_t which,uint8_t* p,uint64_t n){auto& a=*app(h);const auto& s=which==2?a.response:which==1?a.current.extra:a.current.text;if(n!=s.size())return 0;if(n)std::memcpy(p,s.data(),s.size());return s.size();}
void scab_fltk_present(uint64_t h,const uint8_t* p,uint64_t n,uint64_t anchor,uint64_t caret,bool wrap,bool reveal_caret,const uint8_t* t,uint64_t tn,const uint8_t* s,uint64_t sn){
 auto& a=*app(h);const auto next=string(p,n);char* raw=a.buffer.text();const std::string old=raw?raw:"";std::free(raw);
 if(old!=next){size_t first=0;while(first<old.size()&&first<next.size()&&old[first]==next[first])++first;
  while(first>0&&first<next.size()&&(static_cast<unsigned char>(next[first])&0xc0)==0x80)--first;
  size_t suffix=0;while(suffix<old.size()-first&&suffix<next.size()-first&&old[old.size()-1-suffix]==next[next.size()-1-suffix])++suffix;
  while(suffix>0&&next.size()>suffix&&(static_cast<unsigned char>(next[next.size()-suffix])&0xc0)==0x80)--suffix;
  a.buffer.replace(static_cast<int>(first),static_cast<int>(old.size()-suffix),next.substr(first,next.size()-first-suffix).c_str());
 }
 anchor=std::min<uint64_t>(anchor,next.size());caret=std::min<uint64_t>(caret,next.size());
 if(anchor!=caret)a.buffer.select(static_cast<int>(std::min(anchor,caret)),static_cast<int>(std::max(anchor,caret)));else a.buffer.unselect();
 a.editor.insert_position(static_cast<int>(caret));
 if(a.wrapped!=wrap){a.editor.wrap_mode(wrap?Fl_Text_Display::WRAP_AT_BOUNDS:Fl_Text_Display::WRAP_NONE,0);a.wrapped=wrap;}
 // Pointer notifications include scrollbar interaction. Only explicit editing
 // or navigation requests may bring an off-screen caret back into view.
 if(reveal_caret)a.editor.show_insert_position();
 a.window.copy_label(string(t,tn).c_str());a.status.copy_label(string(s,sn).c_str());
 const auto* item=a.menu.find_item("View/Soft Wrap");if(item){if(wrap)const_cast<Fl_Menu_Item*>(item)->set();else const_cast<Fl_Menu_Item*>(item)->clear();}
}
int32_t scab_fltk_pick(uint64_t h,bool save,const uint8_t* p,uint64_t n){
 auto& a=*app(h);Fl_Native_File_Chooser dialog;dialog.title(save?"Save As":"Open File");dialog.type(save?Fl_Native_File_Chooser::BROWSE_SAVE_FILE:Fl_Native_File_Chooser::BROWSE_FILE);
 if(save){dialog.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM);dialog.preset_file(string(p,n).c_str());}
 const int result=dialog.show();if(result==0&&dialog.filename()){a.response=dialog.filename();return 1;}return result==1?0:-1;
}
int32_t scab_fltk_ask(uint64_t h,int32_t kind){
 if(kind==0){Dialog d(Dialog::Kind::Unsaved,"Unsaved Changes","Your changes have not been saved. Save before continuing?");return run_dialog(*app(h),d);}
 if(kind==2){Dialog d(Dialog::Kind::Newlines,"Normalize Line Endings","This file contains mixed line endings. Normalize them when saving?");return run_dialog(*app(h),d);}
 Dialog d(Dialog::Kind::Encoding,"Choose Encoding","This file is not valid UTF-8. Which encoding should be used to open it?");
 return run_dialog(*app(h),d);
}
void scab_fltk_alert(uint64_t h,const uint8_t* p,uint64_t n){Dialog d(Dialog::Kind::Error,"Scab",string(p,n).c_str());run_dialog(*app(h),d);}
void scab_fltk_find(uint64_t h,bool replace,const uint8_t* q,uint64_t qn,const uint8_t* r,uint64_t rn,bool sensitive){auto& a=*app(h);if(!a.search)a.search=std::make_unique<Search>(a.events);auto& d=*a.search;d.query.value(string(q,qn).c_str());d.replacement.value(string(r,rn).c_str());d.sensitive.value(sensitive);d.replacing=replace;d.apply_theme();d.window.show();d.query.take_focus();}
void scab_fltk_paste(uint64_t h){Fl::paste(app(h)->editor,1);}
bool scab_fltk_copy(uint64_t,const uint8_t* p,uint64_t n){Fl::copy(reinterpret_cast<const char*>(p),static_cast<int>(n),1);return Fl::clipboard_contains(Fl::clipboard_plain_text)!=0;}
void scab_fltk_close(uint64_t h){delete app(h);}
}
