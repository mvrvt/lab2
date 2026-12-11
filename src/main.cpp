#include <wx/app.h>

#include "ui/MainFrame.hpp"

class Lab2App final : public wxApp {
public:
    bool OnInit() override {
        auto* frame = new MainFrame();
        SetTopWindow(frame);
        frame->Show();
        return true;
    }
};

wxIMPLEMENT_APP(Lab2App);
