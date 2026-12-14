#pragma once

#include <wx/frame.h>
#include <wx/scrolwin.h>

#include "histogram/Histogram.hpp"
#include "lab2_files/ArraySequence.hpp"

class wxCheckBox;
class wxChoice;
class wxCommandEvent;
class wxSpinCtrl;
class wxTextCtrl;

class MainFrame final : public wxFrame {
public:
    MainFrame();

private:
    HistogramSettings ReadSettings() const;
    MutableArraySequence<Student> ReadStudentInput() const;
    void ShowHistogram(const Histogram& histogram);
    void CompareStudents(const Sequence<Student>& students, const wxString& source = {});

    void OnGenerate(wxCommandEvent& event);
    void OnBuild(wxCommandEvent& event);
    void OnCompare(wxCommandEvent& event);
    void OnCompareFile(wxCommandEvent& event);

    wxTextCtrl* student_input_;
    wxTextCtrl* benchmark_file_;
    wxSpinCtrl* first_year_;
    wxSpinCtrl* last_year_;
    wxSpinCtrl* width_;
    wxChoice* partition_mode_;
    wxTextCtrl* custom_bounds_;
    wxCheckBox* include_last_boundary_;
    wxSpinCtrl* generation_count_;
    wxChoice* backend_;
    wxScrolledWindow* chart_;
};
