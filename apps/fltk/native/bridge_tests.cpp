// Exercise the actual bridge and FLTK scrollbar callbacks in the same process.
// No test-only hooks are exported through the application's C interface.
#include "bridge.cpp"
#include <FL/Fl_Scrollbar.H>
#include <cstdio>

namespace {
void flush_ui() { Fl::check(); Fl::flush(); }

struct Fixture {
    uint64_t handle = scab_fltk_open();
    std::string text;
    Fixture() {
        for (int i = 0; i < 100; ++i)
            text += "Line " + std::to_string(i + 1) + ": " + std::string(180, 'x') + "\n";
    }
    ~Fixture() { if (handle) scab_fltk_close(handle); }
    void present(bool wrap, uint64_t caret = 0, bool reveal = false) {
        constexpr char title[] = "Scab scrollbar regression";
        scab_fltk_present(handle, reinterpret_cast<const uint8_t*>(text.data()), text.size(),
            caret, caret, wrap, reveal, reinterpret_cast<const uint8_t*>(title), sizeof(title)-1, nullptr, 0);
        flush_ui();
    }
    Fl_Scrollbar* bar(bool horizontal) {
        auto& editor = app(handle)->editor;
        for (int i = 0; i < editor.children(); ++i)
            if (auto* b = dynamic_cast<Fl_Scrollbar*>(editor.child(i)))
                if (static_cast<bool>(b->type() & FL_HORIZONTAL) == horizontal) return b;
        return nullptr;
    }
};

bool stays_scrolled(Fixture& f, Fl_Scrollbar& b, int target, bool wrap, const char* label) {
    b.value(target);
    b.do_callback(); // The callback used by arrows, trough clicks and thumb dragging.
    flush_ui();
    const int scrolled = static_cast<int>(b.value());
    if (scrolled != target) {
        std::fprintf(stderr, "SETUP FAIL %s: requested %d, got %d\n", label, target, scrolled);
        return false;
    }
    // Editor::handle queues selection notifications for pointer events. Re-render
    // the unchanged Blood document, as the application's next loop iteration does.
    f.present(wrap);
    const int rendered = static_cast<int>(b.value());
    if (rendered != scrolled) {
        std::fprintf(stderr, "FAIL %s: scrollbar %d -> %d after unchanged presentation\n", label, scrolled, rendered);
        return false;
    }
    return true;
}

bool themes_preserve_state(Fixture& f) {
    auto& a=*app(f.handle);
    f.present(false);
    a.buffer.select(40,70);a.editor.insert_position(40);
    a.editor.scroll(17,200);flush_ui();
    const auto original_view=a.editor.view();
    a.search=std::make_unique<Search>(a.events);
    auto& search=*a.search;
    search.query.value("needle");search.replacement.value("replacement");search.sensitive.value(1);
    search.apply_theme();search.window.show();search.query.insert_position(2,5);search.query.take_focus();
    flush_ui();
    const char* paths[]={"View/Theme/Clear","View/Theme/Graphite","View/Theme/Paper","View/Theme/Classic"};
    for(int round=0;round<3;++round)for(int i=0;i<4;++i) {
        const auto* item=a.menu.find_item(paths[i]);
        if(!item)return false;
        a.events.clear();a.menu.value(item);item->do_callback(&a.menu);flush_ui();
        int first=0,last=0;
        char* raw=a.buffer.text();const std::string text=raw;std::free(raw);
        if(a.theme!=static_cast<scab_theme::Preset>(i) || text!=f.text ||
           !a.buffer.selection_position(&first,&last) || first!=40 || last!=70 ||
           a.editor.insert_position()!=40 || a.editor.view().first!=original_view.first ||
           a.editor.view().x!=original_view.x || !a.events.empty()) {
            std::fprintf(stderr,"FAIL: theme %d changed document, selection, caret, scroll or core events\n",i);return false;
        }
        const auto& p=scab_theme::palette();
        if(a.editor.color()!=p.surface || a.editor.textcolor()!=p.text ||
           search.query.color()!=p.surface || search.query.textcolor()!=p.text ||
           search.next.h()!=p.control_height || std::string(search.query.value())!="needle" ||
           std::string(search.replacement.value())!="replacement" || search.sensitive.value()!=1 ||
           search.query.insert_position()!=2 || search.query.mark()!=5 || Fl::focus()!=&search.query) {
            std::fprintf(stderr,"FAIL: theme %d did not update an open search window or preserve its state\n",i);return false;
        }
        int checked=0;
        for(const auto* path:paths)checked+=a.menu.find_item(path)->value()?1:0;
        if(checked!=1 || !a.menu.find_item(paths[i])->value()) {
            std::fputs("FAIL: theme radio selection\n",stderr);return false;
        }
    }
    search.window.hide();
    // A modal already alive when the palette changes is updated, too.
    Dialog d(Dialog::Kind::Encoding,"Encoding test","Theme regression");
    d.encoding.value(1);a.active_dialog=&d;d.window.show();flush_ui();
    for(auto preset:{scab_theme::Preset::Graphite,scab_theme::Preset::Paper,scab_theme::Preset::Classic,scab_theme::Preset::Clear}) {
        a.set_theme(preset);flush_ui();
        if(d.encoding.value()!=1 || d.encoding.color()!=scab_theme::palette().surface ||
           d.confirm.h()!=scab_theme::palette().control_height) {
            std::fputs("FAIL: active dialog lost state or palette\n",stderr);a.active_dialog=nullptr;return false;
        }
    }
    d.window.hide();a.active_dialog=nullptr;
    // New dialogs inherit the current theme and retain the controller's result codes.
    a.set_theme(scab_theme::Preset::Graphite);
    Dialog unsaved(Dialog::Kind::Unsaved,"Unsaved test","Save changes?");
    unsaved.confirm.do_callback();
    if(unsaved.result!=2)return false;
    unsaved.discard.do_callback();if(unsaved.result!=1)return false;
    Dialog cancelled(Dialog::Kind::Unsaved,"Cancel test","Save changes?");
    cancelled.cancel.do_callback();if(cancelled.result!=0)return false;
    Dialog mixed(Dialog::Kind::Newlines,"Newlines test","Normalize newlines?");
    mixed.confirm.do_callback();if(mixed.result!=1)return false;
    Dialog encoding(Dialog::Kind::Encoding,"Encoding test","Choose encoding");
    encoding.encoding.value(3);encoding.confirm.do_callback();if(encoding.result!=4)return false;
    if(encoding.window.color()!=scab_theme::palette().background)return false;
    // Width changes reflow around the first visible byte instead of following the caret.
    f.present(true);a.editor.scroll(21,0);flush_ui();
    for(int i=0;i<4;++i) {
        const int anchor=a.editor.view().first;
        a.set_theme(static_cast<scab_theme::Preset>(i));flush_ui();
        const int first=a.editor.view().first;
        if(first>anchor || anchor-first>180 || first==0 || a.editor.insert_position()!=0) {
            std::fputs("FAIL: wrapped theme change lost the viewport anchor\n",stderr);return false;
        }
    }
    return true;
}
}

int main(int argc,char** argv) {
    Fixture f;
    if (!f.handle) return 2;
    if(argc==2 && std::string(argv[1])=="--themes") {
        if(!themes_preserve_state(f))return 1;
        std::puts("PASS: runtime themes update windows and dialogs without changing editing or viewport state");
        return 0;
    }
    bool ok = true;
    for (bool wrap : {true, false}) {
        f.present(wrap);
        auto* vertical = f.bar(false);
        auto* horizontal = f.bar(true);
        if (!vertical || !horizontal) return 2;
        ok = stays_scrolled(f, *vertical, 2, wrap, "vertical arrow step") && ok;
        ok = stays_scrolled(f, *vertical, 12, wrap, "vertical trough page") && ok;
        if (!wrap) {
            ok = stays_scrolled(f, *horizontal, 20, wrap, "horizontal arrow step") && ok;
            ok = stays_scrolled(f, *horizontal, 200, wrap, "horizontal trough page") && ok;
        }
        // Actual cursor navigation and repeated searches must still be able to
        // reveal the caret, even when its logical position hasn't changed.
        f.present(wrap, 0, true);
        if (vertical->value() != 1 || (!wrap && horizontal->value() != 0)) {
            std::fputs("FAIL: explicit caret reveal did not restore the origin\n", stderr);
            ok = false;
        }
        f.present(wrap, f.text.size() - 1, true);
        if (vertical->value() <= 12 || (!wrap && horizontal->value() <= 200)) {
            std::fputs("FAIL: navigating to the document end did not reveal the caret\n", stderr);
            ok = false;
        }
        f.present(wrap, 0, true);
    }
    if (!ok) return 1;
    std::puts("PASS: scrollbar callbacks survive unchanged bridge presentation");
    return 0;
}
