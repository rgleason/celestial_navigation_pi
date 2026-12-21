#include <gtest/gtest.h>

#include <cstdlib>
#include <wx/app.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/filename.h>
#include <wx/frame.h>
#include <wx/log.h>
#include <wx/modalhook.h>
#include <wx/notebook.h>
#include <wx/spinctrl.h>
#include <wx/textctrl.h>

#include "LunarResultsDialog.h"
#include "LunarSolutionRecord.h"
#include "SightDialog.h"
#include "mock_plugin_api.h"

namespace {
class Editor : public SightDialog {
 public:
  using SightDialog::SightDialog;
  using SightDialogBase::m_cbArtificialHorizon;
  using SightDialogBase::m_cbBubbleHorizon;
  using SightDialogBase::m_cbDipShort;
  using SightDialogBase::m_sCertaintySeconds;
  using SightDialogBase::m_tIndexError;
  using SightDialogBase::m_tMeasurement;
  using SightDialogBase::m_tCalculations;

  void Page(wxWindow* page) {
    const int index = m_notebook1->FindPage(page);
    ASSERT_NE(wxNOT_FOUND, index);
    m_notebook1->SetSelection(index);
    ASSERT_EQ(page, m_notebook1->GetCurrentPage());
  }
  void Parameters() { Page(m_panel8); }
  void Calculations() { Page(m_panel81); }
  void Observation() { Page(m_panel1); }
  void Click(wxCheckBox* box) {
    ASSERT_TRUE(box->IsEnabled());
    box->SetValue(!box->GetValue());
    wxCommandEvent event(wxEVT_CHECKBOX, box->GetId());
    event.SetEventObject(box);
    box->ProcessWindowEvent(event);
  }
};

class ResultsHook : public wxModalDialogHook {
 public:
  int Enter(wxDialog* dialog) override {
    auto* results = dynamic_cast<LunarResultsDialog*>(dialog);
    EXPECT_NE(nullptr, results);
    if (results) ++visits;
    return wxID_CANCEL;
  }
  int visits = 0;
};

// Compare against the production solver, including the full search trail,
// corrected time, selected solution and derived correction.
void ExpectFresh(const Sight& sight, int clock) {
  Sight direct = sight;
  direct.Recompute(clock);
  ASSERT_TRUE(sight.m_LunarCalculation);
  EXPECT_EQ(direct.m_CalcStr, sight.m_CalcStr);
  EXPECT_EQ(direct.m_CorrectedDateTime, sight.m_CorrectedDateTime);
  EXPECT_EQ(direct.m_TimeCorrection, sight.m_TimeCorrection);
  EXPECT_EQ(direct.m_LunarSolutionValid, sight.m_LunarSolutionValid);
  EXPECT_EQ(direct.m_LunarSolutionError, sight.m_LunarSolutionError);
  EXPECT_EQ(direct.m_LunarSelectedCandidate, sight.m_LunarSelectedCandidate);
  EXPECT_EQ(direct.m_LunarSelectedPosition, sight.m_LunarSelectedPosition);
  EXPECT_EQ(direct.m_LunarCalculation->match_trace.size(),
            sight.m_LunarCalculation->match_trace.size());
}
}  // namespace

// Run this suite alone with CELESTIAL_RUN_UI_TESTS=1 and a display.
TEST(LunarEditorUi, EditsDeferSearchUntilResultsCalculationsOrSave) {
  if (!std::getenv("CELESTIAL_RUN_UI_TESTS")) GTEST_SKIP();
  int argc = 1;
  char name[] = "celestial-lunar-editor";
  char* argv[] = {name, nullptr};
  wxApp::SetInstance(new wxApp);
  ASSERT_TRUE(wxEntryStart(argc, argv));
  ASSERT_TRUE(wxTheApp->CallOnInit());
  delete wxLog::SetActiveTarget(new wxLogStderr);
  wxInitAllImageHandlers();
  SetTestPluginDataRoot(wxFileName(__FILE__).GetPath() + "/..");
  {
    wxFrame frame(nullptr, wxID_ANY, "Lunar editor regression");
    wxDateTime time;
    ASSERT_TRUE(time.ParseISOCombined("2024-06-13T19:26:00"));
    Sight sight(Sight::LUNAR, "Sun", Sight::LUNAR_NEAR, time, 7200,
                85 + 40.3 / 60., 0.2);
    sight.m_LunarMoonAltitude = 34 + 34. / 60.;
    sight.m_LunarBodyAltitude = 51 + 58. / 60.;
    sight.m_LunarMoonLimb = Sight::UPPER;
    sight.m_LunarBodyLimb = Sight::LOWER;
    sight.m_LunarSeparateTimes = true;
    sight.m_LunarBodyTimeOffsetSeconds = 75;
    sight.m_DRLat = 41 + 22. / 60.;
    sight.m_DRLon = -(71 + 29. / 60.);
    sight.m_EyeHeight = 6.1;
    sight.m_Temperature = 23.9;
    sight.m_Pressure = 1019.3;
    sight.m_DipShortDistance = 1.;
    Editor editor(&frame, sight, 0);
    editor.Show();
    wxTheApp->Yield();
    editor.Parameters();
    EXPECT_FALSE(sight.m_LunarCalculation);
    EXPECT_FALSE(editor.m_cbBubbleHorizon->IsEnabled());
    editor.Click(editor.m_cbDipShort);
    EXPECT_TRUE(sight.m_DipShort);
    EXPECT_FALSE(sight.m_LunarCalculation);
    editor.Click(editor.m_cbArtificialHorizon);
    EXPECT_FALSE(sight.m_DipShort);
    EXPECT_TRUE(sight.m_ArtificialHorizon);
    EXPECT_FALSE(sight.m_LunarCalculation);
    editor.Click(editor.m_cbArtificialHorizon);
    EXPECT_FALSE(sight.m_ArtificialHorizon);
    EXPECT_FALSE(sight.m_LunarCalculation);

    editor.Calculations();
    ASSERT_TRUE(sight.m_LunarSolutionValid);
    ExpectFresh(sight, 0);
    const auto solved = sight.m_LunarCalculation;
    const auto inputs = LunarInputSnapshot(sight);
    const auto report = editor.m_tCalculations->GetValue();
    EXPECT_FALSE(report.empty());
    editor.Observation();
    editor.Parameters();
    editor.Calculations();
    EXPECT_EQ(solved, sight.m_LunarCalculation);
    EXPECT_EQ(inputs, LunarInputSnapshot(sight));
    EXPECT_EQ(report, editor.m_tCalculations->GetValue());

    editor.Parameters();
    editor.m_tIndexError->SetValue("-0.8");
    EXPECT_FALSE(sight.m_LunarCalculation);
    EXPECT_FALSE(sight.m_LunarSolutionValid);
    EXPECT_TRUE(sight.m_LunarCandidates.empty());
    EXPECT_FALSE(sight.LunarEphemeris());
    EXPECT_EQ(0, sight.m_TimeCorrection);
    EXPECT_NE(report, editor.m_tCalculations->GetValue());
    editor.Observation();
    ResultsHook hook;
    hook.Register();
    wxCommandEvent event;
    editor.OnFindBody(event);
    hook.Unregister();
    EXPECT_EQ(1, hook.visits);
    EXPECT_NE(solved, sight.m_LunarCalculation);
    ExpectFresh(sight, 0);

    // Typed spin controls can commit without a spin event. The same public
    // call is used by all three save paths, even without visiting a report.
    const auto previous = sight.m_LunarCalculation;
    editor.m_sCertaintySeconds->SetValue(5400);
    editor.Recompute();
    EXPECT_EQ(5400, sight.m_TimeCertainty);
    EXPECT_NE(previous, sight.m_LunarCalculation);
    ExpectFresh(sight, 0);
    editor.SetClockOffset(13);
    editor.Recompute();
    ExpectFresh(sight, 13);
    EXPECT_EQ(time, sight.m_DateTime);
    EXPECT_EQ(75, sight.m_LunarBodyTimeOffsetSeconds);

    // No-solution reports are real results too. Returning to the page must
    // preserve the error and must never resurrect the previous correction.
    editor.m_tMeasurement->SetValue("0");
    EXPECT_FALSE(sight.m_LunarCalculation);
    editor.Calculations();
    ExpectFresh(sight, 13);
    EXPECT_FALSE(sight.m_LunarSolutionValid);
    EXPECT_EQ(0, sight.m_TimeCorrection);
    const auto invalid = sight.m_LunarCalculation;
    editor.Parameters();
    editor.Calculations();
    EXPECT_EQ(invalid, sight.m_LunarCalculation);
    editor.Hide();
  }
  SetTestPluginDataRoot(wxString());
  wxTheApp->OnExit();
  wxEntryCleanup();
}
