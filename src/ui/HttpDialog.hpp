#pragma once

#include <wx/dialog.h>

#include "http/HttpAnalyzer.hpp"

class wxChoice;
class wxListCtrl;
class wxScrolledWindow;
class wxSpinCtrl;
class wxStaticText;
class wxTextCtrl;

class HttpDialog final : public wxDialog {
public:
    explicit HttpDialog(wxWindow* parent);

private:
    void OpenFile();
    void Generate();
    void Analyze(bool compare);
    void ShowAnalysis(const HttpAnalysis& analysis);
    void MarkDirty();

    wxTextCtrl* log_;
    wxSpinCtrl* upper_ms_;
    wxSpinCtrl* width_ms_;
    wxSpinCtrl* generation_count_;
    wxChoice* backend_;
    wxScrolledWindow* chart_;
    wxListCtrl* table_;
    wxStaticText* summary_;
    wxStaticText* interval_summary_;
    wxStaticText* benchmark_;
};
