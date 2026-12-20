#include "PlatformMessageBox.h"
/******************************************************************************
 *
 * Project:  OpenCPN
 * Purpose:  Celestial Navigation Support
 * Author:   Sean D'Epagnier
 *
 ***************************************************************************
 *   Copyright (C) 2015 by Sean D'Epagnier                                 *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************
 *
 */

#include <wx/wx.h>
#include <wx/clipbrd.h>
#include <wx/fileconf.h>
#include <wx/filedlg.h>

#include <wx/filename.h>
#include <wx/menu.h>
#include <wx/stdpaths.h>
#include <wx/imaglist.h>
#include <wx/statbox.h>
#include <wx/utils.h>
#include <wx/textdlg.h>
#include <wx/spinctrl.h>
#include <wx/checkbox.h>
#include <wx/clipbrd.h>

#include "tinyxml.h"

#include "AtomicXmlFile.h"
#include "AndroidFileDialog.h"
#include "DialogGeometry.h"
#include "DialogFocus.h"
#include "ReportListLayout.h"
#include "WxDpiCompat.h"
#include "OcpnApiCompat.h"

#include "celestial_navigation_pi.h"
#include "Sight.h"
#include "SightLogCsv.h"
#include "SightPalette.h"
#include "SightDialog.h"
#include "HorizonEventDialog.h"
#include "PlannerDialog.h"
#include "SightAnalysisDialog.h"
#include "LunarToolsDialog.h"
#include "AlmanacDialog.h"
#include "HtmlHelp.h"
#include "CelestialNavigationDialog.h"
#include "UtcDateTime.h"
#include "AndroidClipboard.h"
#include "Utf8Translation.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <functional>

#if defined(__UNIX__) && !defined(__OCPN__ANDROID__)
#include <limits.h>
#include <unistd.h>
#endif

#ifdef __OCPN__ANDROID__
#include <wx/qt/private/wxQtGesture.h>
#include "AndroidSurface.h"
#endif

/* XPM */
static const char* eye[] = {"20 20 7 1",
                            ". c none",
                            "# c #000000",
                            "a c #333333",
                            "b c #666666",
                            "c c #999999",
                            "d c #cccccc",
                            "e c #ffffff",
                            "....................",
                            "....................",
                            "....................",
                            "....................",
                            ".......######.......",
                            ".....#aabccb#a#.....",
                            "....#deeeddeebcb#...",
                            "..#aeeeec##aceaec#..",
                            ".#bedaeee####dbcec#.",
                            "#aeedbdabc###bcceea#",
                            ".#bedad######abcec#.",
                            "..#be#d######dadb#..",
                            "...#abac####abba#...",
                            ".....##acbaca##.....",
                            ".......######.......",
                            "....................",
                            "....................",
                            "....................",
                            "....................",
                            "...................."};

enum {
  rmVISIBLE = 0,
  rmTYPE,
  rmBODY,
  rmTIME,
  rmMEASUREMENT,
  rmCOLOR,
  rmREMARKS,
  rmMAX
};  // RMColumns;

wxString columns[] = {
    "", _("Type"), _("Body"), _("Time (UTC)"), _("Measurement"),
    _("Color"), _("Remarks"),
};

CelestialNavigationDialog::CelestialNavigationDialog(
    wxWindow* parent, celestial_navigation_pi* ppi)
    : CelestialNavigationDialogBase(parent),
      m_ClockCorrectionDialog(NULL),
      m_FixDialog(NULL),
      m_Plugin(ppi),
      m_ClockCorrection(0),
      m_localTime(NULL),
      m_utcTime(NULL),
      m_timeIntegrityPanel(NULL),
      m_timeIntegrityToggle(NULL),
      m_gnssTime(NULL),
      m_gnssDifference(NULL),
      m_systemTimeStatus(NULL),
      m_sightCorrection(NULL),
      m_markTimeButton(NULL),
      m_copyMarkedUtcButton(NULL),
      m_markedTimeStatus(NULL),
      m_horizonEventButton(NULL),
      m_eclipseButton(NULL),
      m_plannerButton(NULL),
      m_analyzeButton(NULL),
      m_coastalButton(NULL),
      m_almanacButton(NULL),
      m_pdfDocumentationButton(NULL),
      m_accuracyAddonsButton(NULL),
      m_practicalGuideButton(NULL),
      m_practicalGuideHtmlButton(NULL),
      m_manageSightsButton(NULL),
      m_chartDisplayButton(NULL),
      m_eclipseDialog(NULL),
      m_coastalDialog(NULL),
      m_chronyPollTicks(0),
      m_chronyAvailable(false),
      m_hasLastFix(false),
      m_lastFixLatitude(0.0),
      m_lastFixLongitude(0.0) {
  wxFileConfig* pConf = GetOCPNConfigObject();

  pConf->SetPath(_T("/PlugIns/CelestialNavigation"));

  // #ifdef __WXGTK__
  //     Move(0, 0);        // workaround for gtk autocentre dialog behavior
  // #endif
  //     Move(pConf->Read ( _T ( "DialogPosX" ), 20L ), pConf->Read ( _T (
  //     "DialogPosY" ), 20L ));
  wxPoint p = GetPosition();
  pConf->Read(_T ( "DialogX" ), &p.x, p.x);
  pConf->Read(_T ( "DialogY" ), &p.y, p.y);
  SetPosition(p);

  wxSize s = GetSize();
  pConf->Read(_T ( "DialogWidth" ), &s.x, s.x);
  pConf->Read(_T ( "DialogHeight" ), &s.y, s.y);
  SetSize(s);

  // create a image list for the list with just the eye icon
  wxImageList* imglist = new wxImageList(20, 20, true, 1);
  imglist->Add(wxBitmap(eye));
  m_lSights->AssignImageList(imglist, wxIMAGE_LIST_SMALL);

  wxSizer* actionButtons = m_bNewSight->GetContainingSizer();
  m_bFix->SetLabel(_("Fix..."));
  m_horizonEventButton = new wxButton(this, wxID_ANY, _("Horizon Event..."));
  m_horizonEventButton->SetToolTip(
      _("Record an observed sunrise or sunset time and optional bearing"));
  actionButtons->Insert(2, m_horizonEventButton, 0, wxALL | wxEXPAND, 5);
  m_horizonEventButton->Bind(wxEVT_BUTTON,
                             &CelestialNavigationDialog::OnHorizonEvent, this);
  m_plannerButton = new wxButton(this, wxID_ANY, _("Sun && Moon..."));
  m_plannerButton->SetToolTip(
      _("Offline rise, set, twilight, body planning and almanac"));
  actionButtons->Insert(3, m_plannerButton, 0, wxALL | wxEXPAND, 5);
  m_plannerButton->Bind(wxEVT_BUTTON, &CelestialNavigationDialog::OnPlanner,
                        this);
  m_analyzeButton = new wxButton(this, wxID_ANY, _("Analyze Sights..."));
  m_analyzeButton->SetToolTip(
      _("Analyze repeated sights, scatter, bias, trend and outliers"));
  actionButtons->Insert(4, m_analyzeButton, 0, wxALL | wxEXPAND, 5);
  m_analyzeButton->Bind(wxEVT_BUTTON, &CelestialNavigationDialog::OnAnalyze,
                        this);
  m_lunarToolsButton = new wxButton(this, wxID_ANY, _("Lunar Tools..."));
  m_lunarToolsButton->SetToolTip(
      _("Joint lunar sequences, lunar pair planning and sextant checks"));
  actionButtons->Insert(5, m_lunarToolsButton, 0, wxALL | wxEXPAND, 5);
  m_lunarToolsButton->Bind(wxEVT_BUTTON,
                           &CelestialNavigationDialog::OnLunarTools, this);
  m_almanacButton = new wxButton(this, wxID_ANY, _("Generate Almanac..."));
  m_almanacButton->SetMinSize(
      wxSize(std::max(215, m_almanacButton->GetBestSize().x + 30), -1));
  m_almanacButton->SetToolTip(
      _("Build a tailored, completely offline voyage almanac PDF"));
  actionButtons->Insert(6, m_almanacButton, 0, wxALL | wxEXPAND, 5);
  m_almanacButton->Bind(wxEVT_BUTTON,
                        &CelestialNavigationDialog::OnGenerateAlmanac, this);
  m_coastalButton = new wxButton(this, wxID_ANY, _("Coastal Sextant..."));
  m_coastalButton->SetToolTip(
      _("Vertical-angle ranges and horizontal-sextant-angle fixes"));
  actionButtons->Insert(5, m_coastalButton, 0, wxALL | wxEXPAND, 5);
  m_coastalButton->Bind(wxEVT_BUTTON, &CelestialNavigationDialog::OnCoastal,
                        this);
  m_eclipseButton = new wxButton(this, wxID_ANY, _("Eclipses..."));
  m_eclipseButton->SetToolTip(
      _("Find and plot offline solar eclipse paths and local circumstances"));
  actionButtons->Insert(5, m_eclipseButton, 0, wxALL | wxEXPAND, 5);
  m_eclipseButton->Bind(wxEVT_BUTTON, &CelestialNavigationDialog::OnEclipse,
                        this);
  m_pdfDocumentationButton =
      new wxButton(this, wxID_ANY, _("Reference Manual (PDF)..."));
  m_pdfDocumentationButton->SetToolTip(
      _("Open the fixed-layout manual in the system PDF viewer"));
  actionButtons->Insert(actionButtons->GetItemCount() - 1,
                        m_pdfDocumentationButton, 0, wxALL | wxEXPAND, 5);
  m_pdfDocumentationButton->Bind(
      wxEVT_BUTTON, &CelestialNavigationDialog::OnPdfDocumentation, this);
  m_bDocumentation->SetLabel(_("Reference Manual..."));
  m_accuracyAddonsButton = new wxButton(this, wxID_ANY, _("DE440s / DUT1..."));
  m_accuracyAddonsButton->SetToolTip(
      _("Enhanced Accuracy Add-ons: status, verified installation and Earth-rotation updates"));
  m_accuracyAddonsButton->Bind(wxEVT_BUTTON,
      &CelestialNavigationDialog::OnAccuracyAddons, this);
  m_practicalGuideButton = new wxButton(this, wxID_ANY, _("How to Guide (PDF)..."));
  m_practicalGuideButton->Bind(wxEVT_BUTTON, &CelestialNavigationDialog::OnPracticalGuide, this);
  m_practicalGuideHtmlButton = new wxButton(this, wxID_ANY, _("How to Guide..."));
  m_practicalGuideHtmlButton->Bind(wxEVT_BUTTON, &CelestialNavigationDialog::OnPracticalGuideHtml, this);
  m_manageSightsButton = new wxButton(this, wxID_ANY, _("Manage Sights..."));
  m_manageSightsButton->SetToolTip(
      _("Export CSV, back up, import or restore your sight log"));
  m_manageSightsButton->Bind(wxEVT_BUTTON,
                             &CelestialNavigationDialog::OnManageSights, this);

  // Keep sight maintenance together on the left and fix/reference tools on
  // the right. All controls were created above (or by the base dialog); only
  // their positions change. The Time integrity toggle stays with its panel.
  actionButtons->Clear(false);
  auto addAction = [actionButtons](wxWindow* control) {
    actionButtons->Add(control, 0, wxALL | wxEXPAND, 5);
  };
  addAction(m_bNewSight);           addAction(m_bFix);
  addAction(m_bDuplicateSight);     addAction(m_bClockOffset);
  addAction(m_bEditSight);          addAction(m_eclipseButton);
  addAction(m_bDeleteSight);        addAction(m_almanacButton);
  addAction(m_bDeleteAllSights);    actionButtons->Add(0, m_almanacButton->GetBestSize().y);
  addAction(m_manageSightsButton);  addAction(m_practicalGuideHtmlButton);
  addAction(m_horizonEventButton);  addAction(m_practicalGuideButton);
  addAction(m_coastalButton);       addAction(m_bDocumentation);
  addAction(m_plannerButton);       addAction(m_pdfDocumentationButton);
  addAction(m_lunarToolsButton);    addAction(m_accuracyAddonsButton);
  addAction(m_analyzeButton);
  m_chartDisplayButton = new wxButton(this, wxID_ANY, _("Chart display..."));
  m_chartDisplayButton->SetToolTip(_("Set chart-wide line, outline, shading and hover defaults. "
      "Edit each sight's colour and transparency on its Config tab."));
  m_chartDisplayButton->Bind(wxEVT_BUTTON, &CelestialNavigationDialog::OnChartDisplay, this);
  addAction(m_chartDisplayButton);

  m_lSights->InsertColumn(rmVISIBLE, wxT(""));
  for (int i = 1; i < rmMAX; i++) {
    m_lSights->InsertColumn(i, columns[i]);
  }
#ifdef __OCPN__ANDROID__
  m_lSights->SetColumnWidth(rmREMARKS, m_lSights->GetTextExtent(wxString('n', 50)).x + 20);
  for (int column = 0; column < rmREMARKS; ++column)
    m_lSights->SetColumnWidth(column, column == rmVISIBLE
        ? 28 : wxLIST_AUTOSIZE_USEHEADER);
#else
  m_lSights->SetColumnWidth(rmVISIBLE, celestial_ui::FromDIP(m_lSights, 28));
  m_sightColumns = std::make_unique<ReportListLayout>(m_lSights, "Sights", 1);
  m_sightColumns->FitContents({"", "", "", "2000-12-31 23:59:59",
                              "", "", wxString('n', 50)});
#endif

  m_sights_path = celestial_navigation_pi::StandardPath() + _T("Sights.xml");

  m_sortCol = rmTIME;
  m_bSortAsc = false;

  if (!OpenXML(false)) {
    /* create directory for plugin files if it doesn't already exist */
    wxFileName fn(m_sights_path);
    wxFileName fn2 = fn.GetPath();
    if (!fn.DirExists()) {
      fn2.Mkdir();
      fn.Mkdir();
    }
  }

  bool showTimeIntegrity = true;
  pConf->Read(_T("ShowTimeIntegrity"), &showTimeIntegrity, true);
  BuildTimeIntegrityPanel(showTimeIntegrity);
  pConf->Read("ChartLineWidthMm", &m_chartStyle.lineWidthMm, 0.5);
  m_chartStyle.lineWidthMm = std::max(0.2, std::min(2.0, m_chartStyle.lineWidthMm));
  pConf->Read("ChartBandOpacity", &m_chartStyle.bandOpacityPercent, 100);
  pConf->Read("ChartContrastHalo", &m_chartStyle.contrastHalo, true);
  pConf->Read("ChartHoverLabels", &m_chartStyle.hoverLabels, true);
  m_timeTimer.SetOwner(this);
  Bind(wxEVT_TIMER, &CelestialNavigationDialog::OnTimeTimer, this,
       m_timeTimer.GetId());
  if (showTimeIntegrity) {
    QueryChrony();
    UpdateTimeIntegrityPanel();
    m_timeTimer.Start(100);
  }

  // calculate scaler for minimum line width
  double mmx = PlugInGetDisplaySizeMM();
  int sx, sy;
  wxDisplaySize(&sx, &sy);
  m_pix_per_mm = std::isfinite(mmx) && mmx > 0 ? double(sx) / mmx
                                              : 96.0 / 25.4;

#ifdef __OCPN__ANDROID__
  BuildAndroidWorkspace();
#endif

  // Retain the established main-window settings while recovering safely from
  // a removed monitor or a smaller replacement display.
#ifndef __OCPN__ANDROID__
  // A sight log needs room for its time, measurement and Remarks columns.
  // Existing users may still have the original narrow dialog size stored.
  const int minimumWidth = std::min(1100, std::max(580, sx - 40));
  const wxSize minimum = ClientToWindowSize(GetSizer()->CalcMin());
  SetMinSize(wxSize(minimumWidth, minimum.y));
  SetSize(std::max(GetSize().x, minimumWidth),
          std::max(GetSize().y, minimum.y));
#endif
  dialog_geometry::EnsureVisible(this);
#ifndef __OCPN__ANDROID__
  m_dialogFocus = std::make_unique<DialogFocusController>(this);
#endif
}

bool CelestialNavigationDialog::BringToFront() {
#ifdef __OCPN__ANDROID__
  m_androidOverlaysEnabled = true;
  Show();
  Raise();
  return true;
#else
  return m_dialogFocus->BringToFront();
#endif
}

#ifdef __OCPN__ANDROID__
void CelestialNavigationDialog::OnEvtPanGesture(wxQT_PanGestureEvent& event) {
  int x = event.GetOffset().x;
  int y = event.GetOffset().y;

  int dx = x - m_lastPanX;
  int dy = y - m_lastPanY;

  if (event.GetState() == GestureUpdated) {
    wxPoint p = GetPosition();
    wxSize s = GetSize();
    p.x = wxMax(0, p.x + dx);
    p.y = wxMax(0, p.y + dy);
    p.x = wxMin(p.x, ::wxGetDisplaySize().x - s.x);
    p.y = wxMin(p.y, ::wxGetDisplaySize().y - s.y);
    SetPosition(p);
  }
  m_lastPanX = x;
  m_lastPanY = y;
}
#endif

CelestialNavigationDialog::~CelestialNavigationDialog() {
#ifndef __OCPN__ANDROID__
  m_dialogFocus.reset();
  m_sightColumns.reset();
#endif
#ifdef __OCPN__ANDROID__
  // wxQt can retain the native widget after the wx dialog is deleted. Stop
  // its clock before deleting any labels or unloading the plugin library.
  delete m_androidClockTimer;
  m_androidClockTimer = nullptr;
#endif
  m_timeTimer.Stop();
  Unbind(wxEVT_TIMER, &CelestialNavigationDialog::OnTimeTimer, this,
         m_timeTimer.GetId());
  if (m_eclipseDialog) {
#ifdef __OCPN__ANDROID__
    delete m_eclipseDialog;
#else
    m_eclipseDialog->Destroy();
#endif
    m_eclipseDialog = NULL;
  }
  if (m_coastalDialog) {
#ifdef __OCPN__ANDROID__
    delete m_coastalDialog;
#else
    m_coastalDialog->Destroy();
#endif
    m_coastalDialog = NULL;
  }

  wxFileConfig* pConf = GetOCPNConfigObject();
  pConf->SetPath(_T("/PlugIns/CelestialNavigation"));

  wxPoint p = GetPosition();
  pConf->Write(_T ( "DialogX" ), p.x);
  pConf->Write(_T ( "DialogY" ), p.y);

  wxSize s = GetSize();
  if (!m_lSights->IsShown()) {
    s = m_fullSize;
  }
  pConf->Write(_T ( "DialogWidth" ), s.x);
  pConf->Write(_T ( "DialogHeight" ), s.y);
  pConf->Write(_T("ShowTimeIntegrity"),
               m_timeIntegrityToggle && m_timeIntegrityToggle->GetValue());

  SaveXML();
}

namespace {

wxString FormatClock(const wxDateTime& value, const wxDateTime::TimeZone& zone,
                     const wxString& suffix, bool local = false) {
#ifdef __OCPN__ANDROID__
  return UtcDateTime::FormatInstant(value, "%H:%M:%S", local) +
#else
  return value.Format("%H:%M:%S", zone) +
#endif
         wxString::Format(".%d ", value.GetMillisecond() / 100) + suffix;
}

wxString FormatAge(double seconds) {
  if (seconds < 0.0) seconds = 0.0;
  if (seconds < 10.0) return wxString::Format("%.1f s", seconds);
  const long total = static_cast<long>(seconds);
  if (total < 60) return wxString::Format("%ld s", total);
  if (total < 3600)
    return wxString::Format("%ldm %lds", total / 60, total % 60);
  if (total < 86400)
    return wxString::Format("%ldh %ldm", total / 3600, (total % 3600) / 60);
  return wxString::Format("%ldd %ldh", total / 86400, (total % 86400) / 3600);
}

void SetStatusColour(wxStaticText* text, int state) {
  if (!text) return;
  if (state > 0)
    text->SetForegroundColour(wxColour(24, 130, 59));
  else if (state < 0)
    text->SetForegroundColour(wxColour(183, 104, 0));
  else
    text->SetForegroundColour(
        wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
}

wxString SystemTimezoneName() {
#if defined(__UNIX__) && !defined(__OCPN__ANDROID__)
  char target[PATH_MAX + 1];
  const ssize_t length = readlink("/etc/localtime", target, PATH_MAX);
  if (length > 0) {
    target[length] = '\0';
    const wxString path = wxString::FromUTF8(target);
    const wxString marker = "/zoneinfo/";
    const int position = path.Find(marker);
    if (position != wxNOT_FOUND) return path.Mid(position + marker.length());
  }
#endif
  return wxString();
}

}  // namespace

void CelestialNavigationDialog::BuildTimeIntegrityPanel(bool visible) {
  wxStaticBoxSizer* box = new wxStaticBoxSizer(wxVERTICAL, this, wxString());
  wxBoxSizer* header = new wxBoxSizer(wxHORIZONTAL);
  wxStaticText* title = new wxStaticText(this, wxID_ANY, _("Time integrity"));
  wxFont titleFont = title->GetFont();
  titleFont.SetWeight(wxFONTWEIGHT_BOLD);
  title->SetFont(titleFont);
  header->Add(title, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
  header->AddStretchSpacer();
  m_tbHide->SetLabel(_("Hide sight log"));
  m_tbHide->SetToolTip(_("Collapse the list. Use its eye symbols to show or hide chart sights."));
  header->Add(m_tbHide, 0, wxRIGHT, 6);
  m_timeIntegrityToggle =
      new wxToggleButton(this, wxID_ANY,
                         visible ? _("Hide Time") : _("Show Time"));
  m_timeIntegrityToggle->SetToolTip(_("Show or hide the Time integrity panel."));
  m_timeIntegrityToggle->SetValue(visible);
  header->Add(m_timeIntegrityToggle, 0, wxRIGHT, 4);
  box->Add(header, 0, wxEXPAND | wxTOP | wxBOTTOM, 3);

  m_timeIntegrityPanel =
      new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                           wxTAB_TRAVERSAL | wxVSCROLL);
  // Keep this compatible with wxWidgets 3.0 and the Android wxQt port, where
  // wxWindow::FromDIP() is unavailable.  Other plugin scrollers use the same
  // portable pixel sizing convention.
  m_timeIntegrityPanel->SetScrollRate(0, 10);
  // Keep the sight list useful when the saved dialog height or available
  // desktop work area is small.  The complete time-status content remains
  // available through this panel's vertical scrollbar.
  m_timeIntegrityPanel->SetMinSize(wxSize(-1, 220));
  wxBoxSizer* panelSizer = new wxBoxSizer(wxVERTICAL);
  wxFlexGridSizer* grid = new wxFlexGridSizer(0, 2, 4, 10);
  grid->AddGrowableCol(1);

  wxFont clockFont = GetFont();
  clockFont.SetFamily(wxFONTFAMILY_TELETYPE);
  clockFont.SetPointSize(wxMax(14, GetFont().GetPointSize() + 3));
  clockFont.SetWeight(wxFONTWEIGHT_BOLD);

  grid->Add(
      new wxStaticText(m_timeIntegrityPanel, wxID_ANY, _("Computer local")), 0,
      wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
  m_localTime = new wxStaticText(m_timeIntegrityPanel, wxID_ANY, "--:--:--.-");
  m_localTime->SetFont(clockFont);
  grid->Add(m_localTime, 1, wxEXPAND | wxRIGHT, 4);

  grid->Add(new wxStaticText(m_timeIntegrityPanel, wxID_ANY, _("UTC")), 0,
            wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
  m_utcTime =
      new wxStaticText(m_timeIntegrityPanel, wxID_ANY, "--:--:--.- UTC");
  m_utcTime->SetFont(clockFont);
  grid->Add(m_utcTime, 1, wxEXPAND | wxRIGHT, 4);

  grid->Add(
      new wxStaticText(m_timeIntegrityPanel, wxID_ANY, _("GNSS/NMEA UTC")), 0,
      wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
  m_gnssTime =
      new wxStaticText(m_timeIntegrityPanel, wxID_ANY,
                       CN_UTF8_("Not available — no valid RMC/ZDA received"));
  grid->Add(m_gnssTime, 1, wxEXPAND | wxRIGHT, 4);

  grid->Add(new wxStaticText(m_timeIntegrityPanel, wxID_ANY,
                             CN_UTF8_("System − GNSS")),
            0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
  m_gnssDifference =
      new wxStaticText(m_timeIntegrityPanel, wxID_ANY, CN_UTF8_("—"));
  grid->Add(m_gnssDifference, 1, wxEXPAND | wxRIGHT, 4);

  grid->Add(new wxStaticText(m_timeIntegrityPanel, wxID_ANY, _("System clock")),
            0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
  m_systemTimeStatus = new wxStaticText(m_timeIntegrityPanel, wxID_ANY,
                                        CN_UTF8_("Checking chrony…"));
  grid->Add(m_systemTimeStatus, 1, wxEXPAND | wxRIGHT, 4);

  grid->Add(
      new wxStaticText(m_timeIntegrityPanel, wxID_ANY, _("Sight correction")),
      0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxBOTTOM, 4);
  m_sightCorrection = new wxStaticText(m_timeIntegrityPanel, wxID_ANY, "+0 s");
  grid->Add(m_sightCorrection, 1, wxEXPAND | wxRIGHT | wxBOTTOM, 4);

  panelSizer->Add(grid, 0, wxEXPAND | wxALL, 3);
  wxBoxSizer* markRow = new wxBoxSizer(wxHORIZONTAL);
  m_markTimeButton =
      new wxButton(m_timeIntegrityPanel, wxID_ANY, _("Mark time"));
  m_copyMarkedUtcButton =
      new wxButton(m_timeIntegrityPanel, wxID_ANY, _("Copy marked UTC"));
  m_copyMarkedUtcButton->Enable(false);
  m_markedTimeStatus =
      new wxStaticText(m_timeIntegrityPanel, wxID_ANY, _("Clock is live"));
  markRow->Add(m_markTimeButton, 0, wxRIGHT, 5);
  markRow->Add(m_copyMarkedUtcButton, 0, wxRIGHT, 8);
  markRow->Add(m_markedTimeStatus, 1, wxALIGN_CENTER_VERTICAL);
  panelSizer->Add(markRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 7);
  wxStaticText* note = new wxStaticText(
      m_timeIntegrityPanel, wxID_ANY,
      _("GNSS comparison is informational; it never changes sight times or "
        "Clock Offset."));
  wxFont noteFont = note->GetFont();
  noteFont.SetPointSize(wxMax(7, noteFont.GetPointSize() - 1));
  note->SetFont(noteFont);
  panelSizer->Add(note, 0, wxLEFT | wxRIGHT | wxBOTTOM, 7);
  m_timeIntegrityPanel->SetSizer(panelSizer);
  m_timeIntegrityPanel->FitInside();
  box->Add(m_timeIntegrityPanel, 0, wxEXPAND);

  GetSizer()->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);
  m_timeIntegrityToggle->Bind(wxEVT_TOGGLEBUTTON,
                              &CelestialNavigationDialog::OnTimeIntegrityToggle,
                              this);
  m_markTimeButton->Bind(wxEVT_BUTTON, &CelestialNavigationDialog::OnMarkTime,
                         this);
  m_copyMarkedUtcButton->Bind(
      wxEVT_BUTTON, &CelestialNavigationDialog::OnCopyMarkedUtc, this);
  SetTimeIntegrityVisible(visible, true);

  m_gnssTime->SetToolTip(
      _("UTC decoded directly from checksum-valid RMC or ZDA sentences. "
        "Message age includes NMEA/USB/Wi-Fi delivery latency."));
  m_gnssDifference->SetToolTip(
      _("Informational comparison only. It includes receiver, NMEA, USB or "
        "Wi-Fi delivery latency and is not applied to sights."));
  m_systemTimeStatus->SetToolTip(
      _("chrony tracking offset and age of its selected reference update."));
  m_sightCorrection->SetToolTip(
      _("Manual correction applied by the Clock Offset button."));
}

void CelestialNavigationDialog::SetTimeIntegrityVisible(bool visible,
                                                        bool resize) {
  m_timeIntegrityToggle->SetValue(visible);
  m_timeIntegrityToggle->SetLabel(visible ? _("Hide Time") : _("Show Time"));
  m_timeIntegrityPanel->Show(visible);
  if (visible) m_timeIntegrityPanel->FitInside();
  Layout();

  SetMinSize(wxDefaultSize);
  wxSize minimum = GetSizer()->CalcMin();
  if (visible) minimum.x = wxMax(minimum.x, 590);
  SetMinSize(minimum);
  if (resize) {
    const wxSize current = GetSize();
    SetSize(wxMax(current.x, minimum.x), wxMax(current.y, minimum.y));
  }
  m_fullSize = GetSize();
}

void CelestialNavigationDialog::OnTimeIntegrityToggle(wxCommandEvent& event) {
  const bool visible = m_timeIntegrityToggle->GetValue();
  SetTimeIntegrityVisible(visible, true);
  if (visible) {
    QueryChrony();
    UpdateTimeIntegrityPanel();
    m_timeTimer.Start(100);
  } else {
    m_timeTimer.Stop();
  }

  wxFileConfig* config = GetOCPNConfigObject();
  config->SetPath(_T("/PlugIns/CelestialNavigation"));
  config->Write(_T("ShowTimeIntegrity"), visible);
}

void CelestialNavigationDialog::OnMarkTime(wxCommandEvent&) {
  if (m_markedTime.IsValid()) {
    m_markedTime = wxDateTime();
    m_markTimeButton->SetLabel(_("Mark time"));
    m_copyMarkedUtcButton->Enable(false);
    m_markedTimeStatus->SetLabel(_("Clock is live"));
  } else {
    m_markedTime = wxDateTime::UNow();
    m_markTimeButton->SetLabel(_("Release"));
    m_copyMarkedUtcButton->Enable(true);
    m_markedTimeStatus->SetLabel(
        _("Local and UTC clocks held at the marked instant"));
  }
  UpdateTimeIntegrityPanel();
  m_timeIntegrityPanel->FitInside();
  Layout();
}

void CelestialNavigationDialog::OnCopyMarkedUtc(wxCommandEvent&) {
  if (!m_markedTime.IsValid()) return;
#ifndef __OCPN__ANDROID__
  if (!wxTheClipboard->Open()) return;
#endif
  const wxString text =
      UtcDateTime::FormatInstant(m_markedTime, "%Y-%m-%dT%H:%M:%S") +
      wxString::Format(".%03dZ", m_markedTime.GetMillisecond());
#ifdef __OCPN__ANDROID__
  if (!celestial_android::CopyText(text)) return;
#else
  wxTheClipboard->SetData(new wxTextDataObject(text));
  wxTheClipboard->Close();
#endif
  m_markedTimeStatus->SetLabel(_("Marked UTC copied: ") + text);
  m_timeIntegrityPanel->FitInside();
  Layout();
}

bool CelestialNavigationDialog::GetMarkedUtc(wxDateTime* utcFields) const {
  if (!utcFields || !m_markedTime.IsValid()) return false;
  *utcFields = UtcDateTime::FromInstant(m_markedTime);
  return true;
}

void CelestialNavigationDialog::QueryChrony() {
#if defined(__UNIX__) && !defined(__OCPN__ANDROID__)
  wxArrayString output;
  wxArrayString errors;
  const long result =
      wxExecute("chronyc -c tracking", output, errors, wxEXEC_SYNC);
  ChronyTrackingInfo tracking;
  m_chronyAvailable = result == 0 && !output.empty() &&
                      ParseChronyTrackingCsv(output[0], &tracking);
  if (m_chronyAvailable) m_chronyTracking = tracking;
#else
  m_chronyAvailable = false;
#endif
}

void CelestialNavigationDialog::UpdateTimeIntegrityPanel() {
  const wxDateTime systemNow = wxDateTime::UNow();
  const wxDateTime now = m_markedTime.IsValid() ? m_markedTime : systemNow;
  wxString abbreviation = UtcDateTime::FormatInstant(now, "%Z", true);
  wxString numericZone = UtcDateTime::FormatInstant(now, "%z", true);
  if (numericZone.length() == 5)
    numericZone = numericZone.Left(3) + ":" + numericZone.Mid(3);
  wxString localSuffix = abbreviation;
  const wxString timezoneName = SystemTimezoneName();
  if (!timezoneName.empty()) localSuffix += CN_UTF8_(" — ") + timezoneName;
  if (!numericZone.empty()) localSuffix += " (UTC" + numericZone + ")";
  m_localTime->SetLabel(FormatClock(now, wxDateTime::Local, localSuffix, true));
  m_utcTime->SetLabel(FormatClock(now, wxDateTime::UTC, "UTC"));

  const GnssTimeSnapshot gnss = m_Plugin->GetGnssTimeSnapshot();
  if (!gnss.valid) {
    m_gnssTime->SetLabel(CN_UTF8_("Not available — no valid RMC/ZDA received"));
    SetStatusColour(m_gnssTime, 0);
    m_gnssDifference->SetLabel(CN_UTF8_("—"));
    SetStatusColour(m_gnssDifference, 0);
  } else {
    const double ageSeconds = gnss.age_milliseconds / 1000.0;
    if (ageSeconds <= 3.0) {
      const wxDateTime live =
          gnss.utc + wxTimeSpan::Milliseconds(gnss.age_milliseconds);
      m_gnssTime->SetLabel(FormatClock(live, wxDateTime::UTC, "UTC") +
                           CN_UTF8_(" · ") + gnss.source + " age " +
                           FormatAge(ageSeconds));
      SetStatusColour(m_gnssTime, 1);
      const long long difference = static_cast<long long>(
          (systemNow - live).GetMilliseconds().GetValue());
      m_gnssDifference->SetLabel(wxString::Format(
          CN_UTF8_("%+lld ms · includes NMEA delivery latency"), difference));
      SetStatusColour(m_gnssDifference, 1);
    } else {
      m_gnssTime->SetLabel(CN_UTF8_("Stale — last ") + gnss.source + " " +
                           FormatAge(ageSeconds) + _(" ago (reported ") +
                           UtcDateTime::FormatInstant(gnss.utc, "%H:%M:%S") +
                           " UTC)");
      SetStatusColour(m_gnssTime, -1);
      m_gnssDifference->SetLabel(CN_UTF8_("Unavailable — GNSS time is stale"));
      SetStatusColour(m_gnssDifference, -1);
    }
  }

  if (!m_chronyAvailable) {
    m_systemTimeStatus->SetLabel(_("chrony status unavailable"));
    SetStatusColour(m_systemTimeStatus, 0);
  } else {
    const double referenceAge = static_cast<double>(std::time(NULL)) -
                                m_chronyTracking.reference_unix_seconds;
    if (m_chronyTracking.synchronized) {
      m_systemTimeStatus->SetLabel(
          CN_UTF8_("✓ Synchronised by chrony · offset ") +
          wxString::Format("%+.1f ms",
                           1000.0 * m_chronyTracking.system_offset_seconds) +
          CN_UTF8_(" · source update ") + FormatAge(referenceAge) + _(" ago"));
      SetStatusColour(m_systemTimeStatus, 1);
    } else {
      m_systemTimeStatus->SetLabel(CN_UTF8_("⚠ chrony not synchronised — ") +
                                   m_chronyTracking.leap_status);
      SetStatusColour(m_systemTimeStatus, -1);
    }
  }

  m_sightCorrection->SetLabel(wxString::Format("%+d s", m_ClockCorrection));
}

void CelestialNavigationDialog::OnTimeTimer(wxTimerEvent& event) {
  UpdateTimeIntegrityPanel();
  if (++m_chronyPollTicks >= 600) {
    m_chronyPollTicks = 0;
    QueryChrony();
  }
}

#define FAIL(X)  \
  do {           \
    error = X;   \
    goto failed; \
  } while (0)
double AttributeDouble(TiXmlElement* e, const char* name, double def) {
  const char* attr = e->Attribute(name);
  if (!attr) return def;
  double value;
  return wxString::FromUTF8(attr).ToCDouble(&value) ? value : def;
}

int AttributeInt(TiXmlElement* e, const char* name, int def) {
  const char* attr = e->Attribute(name);
  if (!attr) return def;
  char* end;
  long d = strtol(attr, &end, 10);
  if (end == attr) return def;
  return d;
}

bool AttributeBool(TiXmlElement* e, const char* name, bool def) {
  return AttributeInt(e, name, def) != 0;
}

bool CelestialNavigationDialog::ReadSightsXml(
    const wxString& path, std::vector<Sight>* sights, int* clockCorrection,
    std::vector<LunarSolutionRecord>* lunarSolutions, wxString* errorOut,
    bool strict) {
  TiXmlDocument doc;
  wxString error;
  std::vector<Sight> parsed;
  std::vector<LunarSolutionRecord> parsedSolutions;
  int parsedCorrection = 0;

  if (!doc.LoadFile(path.utf8_str()))
    FAIL(_("Failed to load file: ") + path);
  else {
    TiXmlElement* rootElement = doc.RootElement();
    if (!rootElement ||
        strcmp(rootElement->Value(), "OpenCPNCelestialNavigation"))
      FAIL(_("Invalid xml file"));
    TiXmlHandle root(rootElement);

    for (TiXmlElement* e = root.FirstChild().Element(); e;
         e = e->NextSiblingElement()) {
      if (!strcmp(e->Value(), "ClockError")) {
        parsedCorrection = AttributeInt(e, "Seconds", 0);
        parsedSolutions = ReadLunarSolutions(e);
      } else if (!strcmp(e->Value(), "Sight")) {
        Sight s;

        s.m_bVisible = AttributeBool(e, "Visible", true);
        s.m_Type = (Sight::Type)AttributeInt(e, "Type", 0);
        if (s.m_Type < Sight::ALTITUDE || s.m_Type > Sight::HORIZON ||
            !e->Attribute("Body") || !e->Attribute("Date") ||
            !e->Attribute("Time"))
          FAIL(_("A sight has missing or invalid required fields."));
        s.m_Body = wxString::FromUTF8(e->Attribute("Body"));
        s.m_BodyLimb = (Sight::BodyLimb)AttributeInt(e, "BodyLimb", 0);
        s.m_LunarMoonAltitude = AttributeDouble(e, "LunarMoonAltitude", 0);
        s.m_LunarMoonLimb =
            (Sight::BodyLimb)AttributeInt(e, "LunarMoonLimb", 0);
        s.m_LunarBodyAltitude = AttributeDouble(e, "LunarBodyAltitude", 0);
        s.m_LunarBodyLimb =
            (Sight::BodyLimb)AttributeInt(e, "LunarBodyLimb", 0);
        s.m_LunarBodyDistanceLimb = (Sight::BodyLimb)AttributeInt(
            e, "LunarBodyDistanceLimb", Sight::LUNAR_NEAR);
        s.m_LunarMoonAltitudeUncertainty =
            AttributeDouble(e, "LunarMoonAltitudeUncertainty", .2);
        s.m_LunarBodyAltitudeUncertainty =
            AttributeDouble(e, "LunarBodyAltitudeUncertainty", .2);
        s.m_LunarSeparateTimes =
            AttributeInt(e, "LunarSeparateTimes", 0) != 0;
        s.m_LunarTimeIsWatch = AttributeBool(e, "LunarTimeIsWatch", false);
#ifdef __OCPN__ANDROID__
        s.m_LunarMoonTimeOffsetSeconds =
            AttributeDouble(e, "AndroidLunarMoonTimeOffsetSeconds",
                AttributeInt(e, "LunarMoonTimeOffsetSeconds", 0));
#else
        s.m_LunarMoonTimeOffsetSeconds =
            AttributeInt(e, "LunarMoonTimeOffsetSeconds", 0);
#endif
#ifdef __OCPN__ANDROID__
        s.m_LunarBodyTimeOffsetSeconds =
            AttributeDouble(e, "AndroidLunarBodyTimeOffsetSeconds",
                AttributeInt(e, "LunarBodyTimeOffsetSeconds", 0));
#else
        s.m_LunarBodyTimeOffsetSeconds =
            AttributeInt(e, "LunarBodyTimeOffsetSeconds", 0);
#endif
        s.m_LunarMovingObserver =
            AttributeInt(e, "LunarMovingObserver", 0) != 0;
        s.m_LunarCourseTrue = AttributeDouble(e, "LunarCourseTrue", 0.0);
        s.m_LunarSpeedKnots = AttributeDouble(e, "LunarSpeedKnots", 0.0);

        const char* savedDate = e->Attribute("Date");
        const char* savedTime = e->Attribute("Time");
        if (!savedDate || !savedTime) {
          if (strict) FAIL(_("A sight has an invalid date or time."));
          continue;
        }
#ifdef __OCPN__ANDROID__
        if (!UtcDateTime::ParseUtc(wxString::FromUTF8(savedDate) + " " +
                wxString::FromUTF8(savedTime), &s.m_DateTime)) {
          if (strict) FAIL(_("A sight has an invalid date or time."));
          continue;
        }
        const int milliseconds = AttributeInt(e, "Milliseconds", 0);
        if (milliseconds < 0 || milliseconds > 999) {
          if (strict) FAIL(_("A sight has an invalid millisecond value."));
          continue;
        }
        s.m_DateTime.SetMillisecond(milliseconds);
#else
        const bool validDate = s.m_DateTime.ParseISODate(wxString::FromUTF8(savedDate));
        wxDateTime time;
        const bool validTime = time.ParseISOTime(wxString::FromUTF8(savedTime));
        if (validDate && validTime) {
          s.m_DateTime.SetHour(time.GetHour());
          s.m_DateTime.SetMinute(time.GetMinute());
          s.m_DateTime.SetSecond(time.GetSecond());
          s.m_DateTime.SetMillisecond(AttributeInt(e, "Milliseconds", 0));
        } else {
          if (strict) FAIL(_("A sight has an invalid date or time."));
          continue;  // Older releases skipped malformed sight dates on load.
        }
#endif

        s.m_TimeCertainty = AttributeDouble(e, "TimeCertainty", 0);

        s.m_Measurement = AttributeDouble(e, "Measurement", 0);
        s.m_MeasurementCertainty =
            AttributeDouble(e, "MeasurementCertainty", .25);
#ifdef __OCPN__ANDROID__
        // POBsoft (1985-2026): measurement bearing basis is independent of
        // the Find Body DR bearing option. Preserve old-file defaults.
        s.m_bMagneticNorth = AttributeBool(e, "AndroidMagneticAzimuth", true);
#endif

        s.m_EyeHeight = AttributeDouble(e, "EyeHeight", 2);
        s.m_Temperature = AttributeDouble(e, "Temperature", 10);
        s.m_Pressure = AttributeDouble(e, "Pressure", 1010);
        s.m_IndexError = AttributeDouble(e, "IndexError", 0);
        s.m_DipShort = AttributeBool(e, "DipShort", 0);
        s.m_DipShortDistance = AttributeDouble(e, "DipShortDistance", 0);
        s.m_ArtificialHorizon = AttributeBool(e, "ArtificialHorizon", 0);
        // Old files have no BubbleHorizon, even when it is now the default.
        s.m_BubbleHorizon = s.m_Type == Sight::ALTITUDE &&
                            !s.m_ArtificialHorizon && !s.m_DipShort &&
                            AttributeBool(e, "BubbleHorizon", false);

        s.m_ShiftNm = AttributeDouble(e, "ShiftNm", 0);
        s.m_ShiftBearing = AttributeDouble(e, "ShiftBearing", 0);
        s.m_bMagneticShiftBearing = AttributeBool(e, "MagneticShiftBearing", 0);

        if (const char* colourName = e->Attribute("ColourName"))
          s.m_ColourName = wxString::FromUTF8(colourName);
        if (const char* remarks = e->Attribute("Remarks"))
          s.m_Remarks = wxString::FromUTF8(remarks);
        if (const char* colour = e->Attribute("Colour")) {
          wxColour parsedColour(wxString::FromUTF8(colour));
          if (!parsedColour.IsOk())
            FAIL(_("A sight has an invalid colour."));
          s.m_Colour = parsedColour;
        }
        s.m_Colour.Set(s.m_Colour.Red(), s.m_Colour.Green(), s.m_Colour.Blue(),
                       AttributeInt(e, "Transparency", 150));

        // Missing saved DR must block a fix, not invent a position.
        s.m_DRLat = AttributeDouble(e, "DRLat", NAN);
        s.m_DRLon = AttributeDouble(e, "DRLon", NAN);
        s.m_DRBoatPosition = AttributeBool(e, "DRBoatPosition", false);
        s.m_DRMagneticAzimuth = AttributeBool(e, "DRMagneticAzimuth", false);
        s.m_TimeCorrection = AttributeInt(e, "TimeCorrection", 0);

        s.m_HorizonEvent = static_cast<Sight::HorizonEvent>(
            AttributeInt(e, "HorizonEvent", Sight::SUNRISE));
        s.m_HorizonBearingProvided =
            AttributeBool(e, "HorizonBearingProvided", false);
        s.m_HorizonBearingMagnetic =
            AttributeBool(e, "HorizonBearingMagnetic", true);
        s.m_HorizonBearing = AttributeDouble(e, "HorizonBearing", 90);
        s.m_HorizonVariation = AttributeDouble(e, "HorizonVariation", 0);
        s.m_HorizonDeviation = AttributeDouble(e, "HorizonDeviation", 0);
        s.m_HorizonBearingUncertainty =
            AttributeDouble(e, "HorizonBearingUncertainty", 2);
        s.m_HorizonAltitudeUncertainty =
            AttributeDouble(e, "HorizonAltitudeUncertainty", 10);
        s.m_HorizonQuality = AttributeInt(e, "HorizonQuality", 0);
        if (const char* source = e->Attribute("HorizonTimeSource"))
          s.m_HorizonTimeSource = wxString::FromUTF8(source);

        s.m_bCalculated = false;
        s.m_bSelected = false;

        parsed.push_back(std::move(s));
      } else
        FAIL(_("Unrecognized xml node"));
    }
  }

  for (Sight& sight : parsed) {
    if (sight.m_bVisible) {
      sight.Recompute(parsedCorrection);
      sight.RebuildPolygons();
    }
  }

  *sights = std::move(parsed);
  *clockCorrection = parsedCorrection;
  *lunarSolutions = std::move(parsedSolutions);
  if (errorOut) errorOut->clear();
  return true;
failed:
  if (errorOut) *errorOut = error;
  return false;
}

bool CelestialNavigationDialog::OpenXML(bool reportfailure) {
  wxString error;
  std::vector<Sight> parsed;
  std::vector<LunarSolutionRecord> solutions;
  int correction = 0;
  if (!ReadSightsXml(m_sights_path, &parsed, &correction, &solutions, &error,
                     false)) {
    if (reportfailure)
      CelestialMessageBox(error, _("Celestial Navigation"), wxOK | wxICON_ERROR, this);
    return false;
  }
  m_Sights = std::move(parsed);
  m_lunarSolutions = std::move(solutions);
  m_ClockCorrection = correction;
  RebuildList();
#ifdef __OCPN__ANDROID__
  m_lSights->SetColumnWidth(0, 28);
  for (int i = 1; i < rmMAX; i++) {
    m_lSights->SetColumnWidth(i, wxLIST_AUTOSIZE_USEHEADER);
  }
  m_lSights->SetColumnWidth(rmREMARKS, m_lSights->GetTextExtent(wxString('n', 50)).x + 20);
#endif
  if (m_lSights->GetItemCount() > 0) {
    m_Sights[0].SetSelected(true);
    m_lSights->SetItemState(0, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
  }
  RequestRefresh(GetParent());
  return true;
}

void SetFloatAttribute(TiXmlElement* c, const char* label, Sight& s,
                       double value) {
  SetPreciseXmlDouble(c, label, value);
}

bool CelestialNavigationDialog::SaveXML() {
  TiXmlDocument doc;
  TiXmlDeclaration* decl = new TiXmlDeclaration("1.0", "utf-8", "");
  doc.LinkEndChild(decl);

  TiXmlElement* root = new TiXmlElement("OpenCPNCelestialNavigation");
  doc.LinkEndChild(root);

  char version[24];
  sprintf(version, "%d.%d", PLUGIN_VERSION_MAJOR, PLUGIN_VERSION_MINOR);
  root->SetAttribute("version", version);
  root->SetAttribute("creator", "Opencpn Celestial Navigation plugin");

  TiXmlElement* c = new TiXmlElement("ClockError");
  c->SetAttribute("Seconds", m_ClockCorrection);
  // Optional children of an existing node: old readers still load the sights.
  WriteLunarSolutions(c, m_lunarSolutions);
  root->LinkEndChild(c);

  for (Sight& s : m_Sights) {
    TiXmlElement* c = new TiXmlElement("Sight");

    c->SetAttribute("Visible", s.m_bVisible);
    c->SetAttribute("Type", s.m_Type);
    c->SetAttribute("Body", s.m_Body.mb_str());
    c->SetAttribute("BodyLimb", s.m_BodyLimb);
    SetFloatAttribute(c, "LunarMoonAltitude", s, s.m_LunarMoonAltitude);
    c->SetAttribute("LunarMoonLimb", s.m_LunarMoonLimb);
    SetFloatAttribute(c, "LunarBodyAltitude", s, s.m_LunarBodyAltitude);
    c->SetAttribute("LunarBodyLimb", s.m_LunarBodyLimb);
    c->SetAttribute("LunarBodyDistanceLimb", s.m_LunarBodyDistanceLimb);
    SetFloatAttribute(c, "LunarMoonAltitudeUncertainty", s,
                      s.m_LunarMoonAltitudeUncertainty);
    SetFloatAttribute(c, "LunarBodyAltitudeUncertainty", s,
                      s.m_LunarBodyAltitudeUncertainty);
    c->SetAttribute("LunarSeparateTimes", s.m_LunarSeparateTimes ? 1 : 0);
    c->SetAttribute("LunarTimeIsWatch", s.m_LunarTimeIsWatch ? 1 : 0);
#ifdef __OCPN__ANDROID__
    c->SetAttribute("LunarMoonTimeOffsetSeconds", static_cast<int>(std::lround(s.m_LunarMoonTimeOffsetSeconds)));
    SetFloatAttribute(c, "AndroidLunarMoonTimeOffsetSeconds", s, s.m_LunarMoonTimeOffsetSeconds);
#else
    c->SetAttribute("LunarMoonTimeOffsetSeconds",
                    s.m_LunarMoonTimeOffsetSeconds);
#endif
#ifdef __OCPN__ANDROID__
    c->SetAttribute("LunarBodyTimeOffsetSeconds", static_cast<int>(std::lround(s.m_LunarBodyTimeOffsetSeconds)));
    SetFloatAttribute(c, "AndroidLunarBodyTimeOffsetSeconds", s, s.m_LunarBodyTimeOffsetSeconds);
#else
    c->SetAttribute("LunarBodyTimeOffsetSeconds",
                    s.m_LunarBodyTimeOffsetSeconds);
#endif
    c->SetAttribute("LunarMovingObserver",
                    s.m_LunarMovingObserver ? 1 : 0);
    SetFloatAttribute(c, "LunarCourseTrue", s, s.m_LunarCourseTrue);
    SetFloatAttribute(c, "LunarSpeedKnots", s, s.m_LunarSpeedKnots);

#ifdef __OCPN__ANDROID__
    c->SetAttribute("Date", UtcDateTime::FormatUtc(s.m_DateTime, "%Y-%m-%d").mb_str());
#else
    c->SetAttribute("Date", s.m_DateTime.FormatISODate().mb_str());
#endif
#ifdef __OCPN__ANDROID__
    c->SetAttribute("Time", UtcDateTime::FormatUtc(s.m_DateTime, "%H:%M:%S").mb_str());
#else
    c->SetAttribute("Time", s.m_DateTime.FormatISOTime().mb_str());
#endif
    c->SetAttribute("Milliseconds", s.m_DateTime.GetMillisecond());

    SetFloatAttribute(c, "TimeCertainty", s, s.m_TimeCertainty);

    SetFloatAttribute(c, "Measurement", s, s.m_Measurement);
    SetFloatAttribute(c, "MeasurementCertainty", s, s.m_MeasurementCertainty);
#ifdef __OCPN__ANDROID__
    // POBsoft (1985-2026): do not change untouched historical sight records.
    if (!s.m_bMagneticNorth) c->SetAttribute("AndroidMagneticAzimuth", 0);
#endif

    SetFloatAttribute(c, "EyeHeight", s, s.m_EyeHeight);
    SetFloatAttribute(c, "Temperature", s, s.m_Temperature);
    SetFloatAttribute(c, "Pressure", s, s.m_Pressure);
    SetFloatAttribute(c, "IndexError", s, s.m_IndexError);
    c->SetAttribute("DipShort", s.m_DipShort);
    SetFloatAttribute(c, "DipShortDistance", s, s.m_DipShortDistance);
    c->SetAttribute("ArtificialHorizon", s.m_ArtificialHorizon);
    if (s.m_Type == Sight::ALTITUDE)
      c->SetAttribute("BubbleHorizon", s.UsesBubbleHorizon());

    SetFloatAttribute(c, "ShiftNm", s, s.m_ShiftNm);
    SetFloatAttribute(c, "ShiftBearing", s, s.m_ShiftBearing);
    c->SetAttribute("MagneticShiftBearing", s.m_bMagneticShiftBearing);

    c->SetAttribute("ColourName", s.m_ColourName.mb_str());
    if (!s.m_Remarks.empty())
      c->SetAttribute("Remarks", s.m_Remarks.utf8_str());
    c->SetAttribute("Colour", s.m_Colour.GetAsString().mb_str());
    c->SetAttribute("Transparency", s.m_Colour.Alpha());

    SetFloatAttribute(c, "DRLat", s, s.m_DRLat);
    SetFloatAttribute(c, "DRLon", s, s.m_DRLon);
    c->SetAttribute("DRBoatPosition", s.m_DRBoatPosition);
    c->SetAttribute("DRMagneticAzimuth", s.m_DRMagneticAzimuth);
    c->SetAttribute("TimeCorrection", s.m_TimeCorrection);

    c->SetAttribute("HorizonEvent", s.m_HorizonEvent);
    c->SetAttribute("HorizonBearingProvided", s.m_HorizonBearingProvided);
    c->SetAttribute("HorizonBearingMagnetic", s.m_HorizonBearingMagnetic);
    SetFloatAttribute(c, "HorizonBearing", s, s.m_HorizonBearing);
    SetFloatAttribute(c, "HorizonVariation", s, s.m_HorizonVariation);
    SetFloatAttribute(c, "HorizonDeviation", s, s.m_HorizonDeviation);
    SetFloatAttribute(c, "HorizonBearingUncertainty", s,
                      s.m_HorizonBearingUncertainty);
    SetFloatAttribute(c, "HorizonAltitudeUncertainty", s,
                      s.m_HorizonAltitudeUncertainty);
    c->SetAttribute("HorizonQuality", s.m_HorizonQuality);
    c->SetAttribute("HorizonTimeSource", s.m_HorizonTimeSource.mb_str());

    root->LinkEndChild(c);
  }

  if (!celestial_navigation::SaveXmlDocumentAtomically(
          doc, m_sights_path)) {
    CelestialMessageDialog mdlg(this, _("Failed to save xml file: ") + m_sights_path,
                         _("Celestial Navigation"), wxOK | wxICON_ERROR);
    mdlg.ShowModal();
    return false;
  }
  return true;
}

void CelestialNavigationDialog::OnManageSights(wxCommandEvent&) {
#ifdef __OCPN__ANDROID__
  wxDialog sheet(this, wxID_ANY, _("Manage sights"));
  auto* actions = new wxBoxSizer(wxVERTICAL);
  auto addAction = [&](int id, const wxString& label) {
    auto* button = new wxButton(&sheet, wxID_ANY, label);
    button->Bind(wxEVT_BUTTON, [&sheet, id](wxCommandEvent&) {
      sheet.EndModal(id);
    });
    actions->Add(button, 0, wxEXPAND | wxALL, 8);
  };
  const int backupId = wxWindow::NewControlId();
  const int exportId = wxWindow::NewControlId();
  const int addId = wxWindow::NewControlId();
  const int restoreId = wxWindow::NewControlId();
  addAction(backupId, _("Save backup of all sights..."));
  addAction(exportId, _("Export sight log CSV..."));
  addAction(addId, _("Import sights (add to current log)..."));
  addAction(restoreId, _("Restore sights (replace current log)..."));
  sheet.SetSizer(actions);
  const int selection = celestial_android::ModalResult(sheet);
#else
  wxMenu menu;
  const int backupId = wxWindow::NewControlId();
  const int exportId = wxWindow::NewControlId();
  const int addId = wxWindow::NewControlId();
  const int restoreId = wxWindow::NewControlId();
  menu.Append(backupId, _("Save backup of all sights..."));
  menu.Append(exportId, _("Export sight log CSV..."));
  menu.Enable(exportId, !m_Sights.empty());
  menu.AppendSeparator();
  menu.Append(addId, _("Import sights (add to current log)..."));
  menu.Append(restoreId, _("Restore sights (replace current log)..."));
  const int selection = GetPopupMenuSelectionFromUser(
      menu, m_manageSightsButton->GetPosition() +
                wxPoint(0, m_manageSightsButton->GetSize().y));
#endif
  if (selection == backupId)
    BackupSights();
  else if (selection == exportId)
    ExportSightsCsv();
  else if (selection == addId)
    ImportSights(false);
  else if (selection == restoreId)
    ImportSights(true);
}

void CelestialNavigationDialog::ExportSightsCsv() {
#ifdef __OCPN__ANDROID__
  wxString directory = *GetpPrivateApplicationDataLocation();
#elif wxCHECK_VERSION(3, 1, 0)
  wxString directory =
      wxStandardPaths::Get().GetUserDir(wxStandardPaths::Dir_Downloads);
#else
  wxString directory = wxStandardPaths::Get().GetDocumentsDir();
#endif
  if (!wxFileName::DirExists(directory)) directory = wxGetHomeDir();
  const wxString filename =
      "Sight-log-" + wxDateTime::Now().Format("%Y%m%d-%H%M%S") + ".csv";
  CelestialFileDialog dialog(this, _("Export sight log"), directory, filename,
                             _("CSV files (*.csv)|*.csv"),
                             wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
  if (dialog.ShowModal() != wxID_OK) return;
  wxString error;
  if (!ExportSightsCsvTo(dialog.GetPath(), &error)) {
    CelestialMessageBox(error, _("Export failed"), wxOK | wxICON_ERROR, this);
    return;
  }
  CelestialMessageBox(_("Sight log exported to:") + "\n" + dialog.GetPath(),
                       _("Export complete"), wxOK | wxICON_INFORMATION, this);
}

bool CelestialNavigationDialog::ExportSightsCsvTo(const wxString& path,
                                                wxString* error) {
  wxFileName destination(path), current(m_sights_path);
  destination.Normalize(wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE);
  current.Normalize(wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE);
  if (destination.SameAs(current)) {
    if (error) *error = _("Choose a different filename for the export.");
    return false;
  }
  const wxString csv = SightLogCsv(m_Sights, m_ClockCorrection);
  return celestial_navigation::ReplaceFileAtomically(
      path, [&csv](wxTempFile& file) {
        // A UTF-8 BOM lets spreadsheet applications recognise degree signs,
        // hemisphere labels and Unicode remarks on every desktop platform.
        const auto utf8 = csv.utf8_str();
        return file.Write("\xef\xbb\xbf", 3) && file.Write(utf8.data(), utf8.length());
      }, error);
}

void CelestialNavigationDialog::BackupSights() {
#ifdef __OCPN__ANDROID__
  wxString directory = *GetpPrivateApplicationDataLocation();
#elif wxCHECK_VERSION(3, 1, 0)
  wxString directory =
      wxStandardPaths::Get().GetUserDir(wxStandardPaths::Dir_Downloads);
#else
  // wx 3.0 has no portable Downloads lookup; keep the save location selectable.
  wxString directory = wxStandardPaths::Get().GetDocumentsDir();
#endif
  if (!wxFileName::DirExists(directory)) directory = wxGetHomeDir();
  const wxString filename =
      "Sights-" + wxDateTime::Now().Format("%Y%m%d-%H%M%S") + ".xml";
  CelestialFileDialog dialog(this, _("Save a copy of all sights"), directory, filename,
                      _("Celestial Navigation XML (*.xml)|*.xml"),
                      wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
  if (dialog.ShowModal() != wxID_OK) return;
  wxString error;
  if (!BackupSightsTo(dialog.GetPath(), &error)) {
    CelestialMessageBox(error, _("Backup not saved"), wxOK | wxICON_ERROR, this);
    return;
  }
  CelestialMessageBox(_("Sight log saved to:") + "\n" + dialog.GetPath(),
               _("Backup complete"), wxOK | wxICON_INFORMATION, this);
}

bool CelestialNavigationDialog::BackupSightsTo(const wxString& path,
                                                wxString* error) {
  wxFileName destination(path);
  wxFileName current(m_sights_path);
  destination.Normalize();
  current.Normalize();
  if (destination.GetFullPath() == current.GetFullPath()) {
    if (error) *error = _("Choose a different filename for the backup.");
    return false;
  }
  if (!SaveXML()) {
    if (error) *error = _("The current sight log could not be saved.");
    return false;
  }
  return celestial_navigation::CopyFileAtomically(m_sights_path, path, error);
}

bool CelestialNavigationDialog::ImportSightsFile(
    const wxString& path, bool replace, wxString* safetyBackup,
    wxString* error) {
  std::vector<Sight> incoming;
  std::vector<LunarSolutionRecord> solutions;
  int correction = 0;
  if (!ReadSightsXml(path, &incoming, &correction, &solutions, error))
    return false;
  return ApplyImportedSights(std::move(incoming), correction,
                             std::move(solutions), replace, safetyBackup,
                             error);
}

void CelestialNavigationDialog::ImportSights(bool replace) {
  CelestialFileDialog dialog(this, replace ? _("Restore a sight log")
                                    : _("Import sights into the current log"),
                      wxEmptyString, wxEmptyString,
                      _("Celestial Navigation XML (*.xml)|*.xml"),
                      wxFD_OPEN | wxFD_FILE_MUST_EXIST);
  if (dialog.ShowModal() != wxID_OK) return;
  std::vector<Sight> incoming;
  std::vector<LunarSolutionRecord> incomingSolutions;
  int incomingCorrection = 0;
  wxString error;
  if (!ReadSightsXml(dialog.GetPath(), &incoming, &incomingCorrection,
                     &incomingSolutions, &error)) {
    CelestialMessageBox(error, _("Import failed"), wxOK | wxICON_ERROR, this);
    return;
  }
  if (!replace && incomingCorrection != m_ClockCorrection) {
    CelestialMessageBox(
        _("This file uses a different clock correction. Adding its sights "
          "would give them the wrong times. Restore the complete file instead, "
          "or make the clock corrections match before importing."),
        _("Import stopped"), wxOK | wxICON_ERROR, this);
    return;
  }
  if (incoming.empty() && !replace) {
    CelestialMessageBox(_("The selected file contains no sights."),
                 _("Nothing to import"), wxOK | wxICON_INFORMATION, this);
    return;
  }
  const wxString prompt =
      replace ? wxString::Format(
                    _("Replace the current %lu sights with %lu sights from "
                      "the selected file? A safety backup will be saved first."),
                    static_cast<unsigned long>(m_Sights.size()),
                    static_cast<unsigned long>(incoming.size()))
              : wxString::Format(
                    _("Add %lu sights to the current log? A safety backup "
                      "will be saved first. Lunar solution records from the "
                      "selected file will also be added."),
                    static_cast<unsigned long>(incoming.size()));
  if (CelestialMessageBox(prompt, replace ? _("Restore sight log")
                                  : _("Import sights"),
                   wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION, this) != wxYES)
    return;
  wxString safety;
  if (!ApplyImportedSights(std::move(incoming), incomingCorrection,
                           std::move(incomingSolutions), replace, &safety,
                           &error)) {
    CelestialMessageBox(error, _("Import failed"), wxOK | wxICON_ERROR, this);
    return;
  }
  CelestialMessageBox(_("Sight log updated. The previous log was saved to:") +
                   "\n" + safety,
               _("Import complete"), wxOK | wxICON_INFORMATION, this);
}

bool CelestialNavigationDialog::ApplyImportedSights(
    std::vector<Sight> incoming, int incomingCorrection,
    std::vector<LunarSolutionRecord> incomingSolutions, bool replace,
    wxString* safetyBackup, wxString* error) {
  if (!replace && incomingCorrection != m_ClockCorrection) {
    if (error) *error = _("The imported file uses a different clock correction.");
    return false;
  }
  if (!replace && incoming.empty()) {
    if (error) *error = _("The imported file contains no sights.");
    return false;
  }
  if (!SaveXML()) {
    if (error) *error = _("The current sight log could not be saved.");
    return false;
  }
  const wxDateTime now = wxDateTime::UNow();
  const wxString stamp = now.Format("%Y%m%d-%H%M%S") +
                         wxString::Format("-%03d", now.GetMillisecond());
  const wxFileName current(m_sights_path);
  const wxString safetyStem =
      current.GetPathWithSep() + "Sights-before-import-" + stamp;
  wxString safety = safetyStem + ".xml";
  for (int suffix = 2; wxFileExists(safety); ++suffix)
    safety = safetyStem + wxString::Format("-%d.xml", suffix);
  if (!celestial_navigation::CopyFileAtomically(m_sights_path, safety,
                                                error)) {
    return false;
  }

  std::vector<Sight> previous = m_Sights;
  std::vector<LunarSolutionRecord> previousSolutions = m_lunarSolutions;
  const int previousCorrection = m_ClockCorrection;
  if (replace) {
    m_Sights = std::move(incoming);
    m_lunarSolutions = std::move(incomingSolutions);
    m_ClockCorrection = incomingCorrection;
  } else {
    m_Sights.insert(m_Sights.end(), incoming.begin(), incoming.end());
    m_lunarSolutions.insert(m_lunarSolutions.end(), incomingSolutions.begin(),
                            incomingSolutions.end());
  }
  RebuildList(false);
  if (!SaveXML()) {
    m_Sights = std::move(previous);
    m_lunarSolutions = std::move(previousSolutions);
    m_ClockCorrection = previousCorrection;
    RebuildList(false);
    if (error) *error = _("The imported sight log could not be saved.");
    return false;
  }
  if (m_FixDialog) m_FixDialog->Update(m_ClockCorrection);
  RequestRefresh(GetParent());
  if (safetyBackup) *safetyBackup = safety;
  if (error) error->clear();
  return true;
}

bool compareSightAsc(const Sight& a, const Sight& b, int sortCol) {
  switch (sortCol) {
    case rmVISIBLE:
      if (a.m_bVisible != b.m_bVisible) return a.m_bVisible < b.m_bVisible;
      break;
    case rmTYPE:
      if (a.m_Type != b.m_Type) return a.m_Type < b.m_Type;
      break;
    case rmBODY:
      if (a.m_Body != b.m_Body) return a.m_Body < b.m_Body;
      break;
    default:
    case rmTIME:
      if (a.m_DateTime != b.m_DateTime) return a.m_DateTime < b.m_DateTime;
      break;
    case rmMEASUREMENT:
      if (a.m_Measurement != b.m_Measurement)
        return a.m_Measurement < b.m_Measurement;
      break;
    case rmCOLOR:
      if (a.m_Colour.GetAsString() != b.m_Colour.GetAsString())
        return a.m_Colour.GetAsString() < b.m_Colour.GetAsString();
      break;
    case rmREMARKS:
      if (a.m_Remarks != b.m_Remarks) return a.m_Remarks < b.m_Remarks;
      break;
  }

  if (a.m_bVisible != b.m_bVisible) return a.m_bVisible < b.m_bVisible;
  if (a.m_Type != b.m_Type) return a.m_Type < b.m_Type;
  if (a.m_Body != b.m_Body) return a.m_Body < b.m_Body;
  if (a.m_DateTime != b.m_DateTime) return a.m_DateTime < b.m_DateTime;
  if (a.m_Measurement != b.m_Measurement)
    return a.m_Measurement < b.m_Measurement;
  if (a.m_Colour.GetAsString() != b.m_Colour.GetAsString())
    return a.m_Colour.GetAsString() < b.m_Colour.GetAsString();

#ifdef __OCPN__ANDROID__
  return false;
#else
  return true;
#endif
}

bool compareSight(const Sight& a, const Sight& b, int sortCol, bool sortAsc) {
#ifdef __OCPN__ANDROID__
  return sortAsc ? compareSightAsc(a, b, sortCol) : compareSightAsc(b, a, sortCol);
#else
  return sortAsc ? compareSightAsc(a, b, sortCol)
                 : !compareSightAsc(a, b, sortCol);
#endif
}

void CelestialNavigationDialog::RebuildList(bool persist) {
  using namespace std::placeholders;
  std::sort(m_Sights.begin(), m_Sights.end(),
            std::bind(compareSight, _1, _2, m_sortCol, m_bSortAsc));

#if wxCHECK_VERSION(3, 1, 6)
  m_lSights->ShowSortIndicator(m_sortCol, m_bSortAsc);
#else
  wxListItem item;
  item.SetMask(wxLIST_MASK_TEXT);
  for (int i = 0; i < rmMAX; i++) {
    m_lSights->GetColumn(i, item);
    item.SetText(columns[i]);
    m_lSights->SetColumn(i, item);
  }
  m_lSights->GetColumn(m_sortCol, item);
  item.SetText(columns[m_sortCol] + (m_bSortAsc ? _T(" ^") : _T(" v")));
  m_lSights->SetColumn(m_sortCol, item);
#endif

  m_lSights->DeleteAllItems();
  for (Sight& s : m_Sights) {
    wxListItem item;
    item.SetId(m_lSights->GetItemCount());
    item.SetMask(item.GetMask() | wxLIST_MASK_TEXT);
    int idx = m_lSights->InsertItem(item);
    m_lSights->SetItemImage(idx, s.IsVisible() ? 0 : -1);
    m_lSights->SetItem(idx, rmTYPE,
                       s.m_Type == Sight::HORIZON ? s.HorizonEventName()
                                                  : SightType[s.m_Type]);
    m_lSights->SetItem(idx, rmBODY, s.m_Body);
    wxDateTime dt = s.m_DateTime;
    m_lSights->SetItem(idx, rmTIME,
                       dt.FormatISODate() + _T(" ") + dt.FormatISOTime());
    m_lSights->SetItem(idx, rmMEASUREMENT,
                       s.m_Type == Sight::HORIZON
                           ? s.HorizonMeasurementText()
                           : toSDMM_PlugIn(0, s.m_Measurement, true));
    if (s.m_Type == Sight::LUNAR)
      m_lSights->SetItem(
          idx, rmCOLOR,
          _("Time Correction") +
              wxString::Format(_T(": %ld s"), s.m_TimeCorrection));
    else
      m_lSights->SetItem(idx, rmCOLOR, s.m_ColourName.empty()
          ? SightColourLabel(s.m_Colour) : s.m_ColourName);
    m_lSights->SetItem(idx, rmREMARKS, s.m_Remarks);

    if (s.IsSelected()) {
      m_lSights->SetItemState(idx, wxLIST_STATE_SELECTED,
                              wxLIST_STATE_SELECTED);
      m_lSights->EnsureVisible(idx);
    }
  }

#ifndef __OCPN__ANDROID__
  if (m_sightColumns)
    m_sightColumns->FitContents({"", "", "", "2000-12-31 23:59:59",
                                "", "", wxString('n', 50)});
#endif
  UpdateButtons();
  UpdateFix();
  if (persist) SaveXML();
#ifdef __OCPN__ANDROID__
  RefreshAndroidCards();
#endif
}

void CelestialNavigationDialog::UpdateSight(int idx) {
  Sight& s = m_Sights[idx];

  // then add sights to the listctrl
  m_lSights->SetItem(
      idx, rmTYPE,
      s.m_Type == Sight::HORIZON ? s.HorizonEventName() : SightType[s.m_Type]);
  m_lSights->SetItem(idx, rmBODY, s.m_Body);
  wxDateTime dt = s.m_DateTime;
  m_lSights->SetItem(idx, rmTIME,
                     dt.FormatISODate() + _T(" ") + dt.FormatISOTime());
  m_lSights->SetItem(idx, rmMEASUREMENT,
                     s.m_Type == Sight::HORIZON
                         ? s.HorizonMeasurementText()
                         : wxString::Format(_T("%.5f"), s.m_Measurement));
  if (s.m_Type == Sight::LUNAR)
    m_lSights->SetItem(idx, rmCOLOR,
                       _("Time Correction") +
                           wxString::Format(_T(": %ld s"), s.m_TimeCorrection));
  else
    m_lSights->SetItem(idx, rmCOLOR, s.m_ColourName.empty()
        ? SightColourLabel(s.m_Colour) : s.m_ColourName);
  m_lSights->SetItem(idx, rmREMARKS, s.m_Remarks);

  UpdateButtons();
  UpdateFix();
  SaveXML();
#ifdef __OCPN__ANDROID__
  RefreshAndroidCards();
#endif
}

void CelestialNavigationDialog::UpdateSights() {
  for (int i = 0; i < m_lSights->GetItemCount(); i++) UpdateSight(i);
}

void CelestialNavigationDialog::UpdateButtons() {
  // enable/disable buttons
  long selectedIndex = SelectedSightIndex();
  bool enable = !(selectedIndex < 0);

  m_bEditSight->Enable(enable);
  m_bDeleteSight->Enable(enable);
  m_bDeleteAllSights->Enable(m_lSights->GetItemCount() > 0);
  m_bDeleteSight->Enable(enable);
}

void CelestialNavigationDialog::UpdateFix() {
  if (m_FixDialog) m_FixDialog->Update(m_ClockCorrection);
}

void CelestialNavigationDialog::OnNew(wxCommandEvent& event) {
#ifdef __OCPN__ANDROID__
  wxDateTime now = UtcDateTime::Now();
#else
  wxDateTime now = wxDateTime::Now().ToUTC();
#endif

  Sight ns(Sight::ALTITUDE, _("Sun"), Sight::LOWER, now, 0, 0, 10);
  wxDateTime markedUtc;
  GetMarkedUtc(&markedUtc);
  SightDialog dialog(this, ns, m_ClockCorrection, markedUtc,
                     SightDialog::Mode::Create);

  dialog.ShowModal();
  if (dialog.Accepted()) {
    dialog.Recompute();
    if (ns.m_bVisible) {
      ns.RebuildPolygons();
    }
    ns.SetSelected(true);
    for (Sight& s : m_Sights) s.SetSelected(false);
    m_Sights.push_back(std::move(ns));
    RebuildList();
    RequestRefresh(GetParent());
  }
}

wxString CelestialNavigationDialog::CurrentTimeCaptureSummary() {
  QueryChrony();
  UpdateTimeIntegrityPanel();
  wxString summary = m_systemTimeStatus ? m_systemTimeStatus->GetLabel()
                                        : _("System UTC status unavailable");
  const GnssTimeSnapshot gnss = m_Plugin->GetGnssTimeSnapshot();
  if (gnss.valid && gnss.age_milliseconds <= 3000)
    summary += _("; GNSS comparison current (") + gnss.source + ")";
  return summary;
}

void CelestialNavigationDialog::OnHorizonEvent(wxCommandEvent& event) {
  const wxDateTime now = UtcDateTime::Now();
  const wxDateTime localNow = wxDateTime::Now();
  Sight sight(Sight::HORIZON, _T("Sun"), Sight::UPPER, now, 2, 0, 10);
  sight.m_HorizonEvent =
      localNow.GetHour() < 12 ? Sight::SUNRISE : Sight::SUNSET;
  sight.m_HorizonBearing =
      sight.m_HorizonEvent == Sight::SUNRISE ? 90.0 : 270.0;

  wxFileConfig* config = GetOCPNConfigObject();
  config->SetPath(_T("/PlugIns/CelestialNavigation"));
  config->Read(_T("HorizonMagneticVariation"), &sight.m_HorizonVariation, 0.0);
  config->Read(_T("HorizonCompassDeviation"), &sight.m_HorizonDeviation, 0.0);
  config->Read(_T("HorizonBearingUncertainty"),
               &sight.m_HorizonBearingUncertainty, 2.0);
  config->Read(_T("HorizonAltitudeUncertainty"),
               &sight.m_HorizonAltitudeUncertainty, 10.0);
  config->Read(_T("HorizonQuality"), &sight.m_HorizonQuality, 0);

  HorizonEventDialog dialog(this, sight, m_ClockCorrection,
                            CurrentTimeCaptureSummary(),
                            HorizonEventDialog::Mode::Create);
#ifdef __OCPN__ANDROID__
  if (celestial_android::ModalResult(dialog) != wxID_OK) return;
#else
  if (dialog.ShowModal() != wxID_OK) return;
#endif

  sight.Recompute(m_ClockCorrection);
  sight.RebuildPolygons();
  sight.SetSelected(true);
  for (Sight& existing : m_Sights) existing.SetSelected(false);
  m_Sights.push_back(std::move(sight));
  RebuildList();
  RequestRefresh(GetParent());
}

void CelestialNavigationDialog::OnEclipse(wxCommandEvent&) {
  if (!m_eclipseDialog) m_eclipseDialog = new EclipseDialog(this, m_Plugin);
  else m_eclipseDialog->RefreshInstalledData();
  m_eclipseDialog->Show();
  m_eclipseDialog->Raise();
}

void CelestialNavigationDialog::OnAccuracyAddons(wxCommandEvent&) {
  // The retained modeless eclipse window can have a background installation
  // running. Keep its staging files under one controller until it finishes.
  if (m_eclipseDialog && m_eclipseDialog->IsInstallingData()) {
    m_eclipseDialog->Show(); m_eclipseDialog->Raise();
    CelestialMessageBox(_("Astronomy data is being checked or installed in Eclipses. "
        "Wait for it to finish, or cancel the installation there, then open DE440s / DUT1."),
        _("Enhanced Accuracy Add-ons"), wxOK | wxICON_INFORMATION, this);
    return;
  }
  EclipseDialog dialog(this, m_Plugin, EclipseDialog::View::AccuracyAddons);
#ifdef __OCPN__ANDROID__
  celestial_android::ModalResult(dialog);
#else
  dialog.ShowModal();
#endif
  if (m_eclipseDialog) m_eclipseDialog->RefreshInstalledData();
}

void CelestialNavigationDialog::OnCoastal(wxCommandEvent&) {
  if (!m_coastalDialog) m_coastalDialog = new CoastalNavigationDialog(this);
  m_coastalDialog->Show();
  m_coastalDialog->Raise();
}

void CelestialNavigationDialog::OnPlanner(wxCommandEvent&) {
  PlannerDialog dialog(this);
  dialog.ShowModal();
}

void CelestialNavigationDialog::OnLunarTools(wxCommandEvent&) {
  LunarToolsDialog dialog(this);
  dialog.ShowModal();
}

void CelestialNavigationDialog::OnGenerateAlmanac(wxCommandEvent&) {
  OpenAlmanacForRoute();
}

void CelestialNavigationDialog::OpenAlmanacForRoute(
    const wxString& routeGuid) {
  AlmanacDialog dialog(this, routeGuid);
  dialog.ShowModal();
}

void CelestialNavigationDialog::RunPlannerIntegrationScenario() {
  wxString scenario;
  wxGetEnv("CELESTIAL_GUI_TEST_DIALOG", &scenario);
  scenario.MakeLower();
  wxLogMessage("Celestial GUI integration scenario: %s", scenario);

  if (scenario == "main") return;

  if (scenario == "fix") {
    wxCommandEvent event;
    OnFix(event);
    if (m_FixDialog) m_FixDialog->RunIntegrationScenario();
    return;
  }

  if (scenario == "analyzer") {
    SightAnalysisDialog* dialog = new SightAnalysisDialog(this);
    dialog->Show();
    dialog->Raise();
    return;
  }

  if (scenario == "almanac") {
    wxString preferredRoute;
#ifndef UNIT_TESTS
    wxString useFirstRoute;
    if (wxGetEnv("CELESTIAL_GUI_TEST_FIRST_ROUTE", &useFirstRoute) &&
        useFirstRoute == "1") {
      const wxArrayString routes = GetRouteGUIDArray();
      if (!routes.IsEmpty()) preferredRoute = routes[0];
    }
#endif
    AlmanacDialog* dialog = new AlmanacDialog(this, preferredRoute);
    wxString pageText;
    long page = 0;
    if (wxGetEnv("CELESTIAL_GUI_TEST_PAGE", &pageText))
      pageText.ToLong(&page);
    dialog->SelectIntegrationPage(static_cast<int>(page));
    dialog->Show();
    dialog->Raise();
    wxTheApp->CallAfter([dialog]() {
      if (dialog) {
        dialog->Raise();
        dialog->SetFocus();
      }
    });
    return;
  }

  if (scenario == "lunar") {
    wxString seedLunars;
    if (wxGetEnv("CELESTIAL_GUI_TEST_SEED_LUNARS", &seedLunars) &&
        seedLunars == "1") {
      m_Sights.clear();
      const wxDateTime reference = UtcDateTime::Now();
      const lunar_distance::GeographicPoint known_position(0.0, 0.0);
      const wxString bodies[] = {_T("Sun"), _T("Mercury"), _T("Regulus")};
      for (int index = 0; index < 3; ++index) {
        Sight sight(Sight::LUNAR, bodies[index], Sight::LUNAR_NEAR,
                    UtcDateTime::AddSeconds(reference, index * 600.0),
                    4.0 * 3600.0, 30.0, 0.2);
        sight.m_LunarMoonAltitude = 30.0;
        sight.m_LunarBodyAltitude = 30.0;
        sight.m_LunarMoonLimb = Sight::CENTER;
        sight.m_LunarBodyLimb = Sight::CENTER;
        sight.m_LunarBodyDistanceLimb = Sight::CENTER;
        sight.m_LunarMoonAltitudeUncertainty = 0.2;
        sight.m_LunarBodyAltitudeUncertainty = 0.2;
        sight.m_DRLat = known_position.latitude_deg;
        sight.m_DRLon = known_position.longitude_deg;
        sight.m_DRBoatPosition = false;
        sight.Recompute(0);
        const auto predicted = lunar_distance::PredictTimeTaggedObservation(
            sight.LunarObservation(), sight.LunarEphemeris(), 0.0,
            known_position);
        if (!predicted.valid) continue;
        sight.m_Measurement = predicted.raw_distance_deg;
        sight.m_LunarMoonAltitude = predicted.moon_altitude_deg;
        sight.m_LunarBodyAltitude = predicted.body_altitude_deg;
        sight.Recompute(0);
        m_Sights.push_back(std::move(sight));
      }
      RebuildList();
    }
    LunarToolsDialog* dialog = new LunarToolsDialog(this);
    wxString pageText;
    long page = 0;
    if (wxGetEnv("CELESTIAL_GUI_TEST_PAGE", &pageText)) pageText.ToLong(&page);
    dialog->SelectPageForIntegration(page < 0 ? 0 : static_cast<unsigned>(page));
    dialog->Show();
    dialog->Raise();
    return;
  }

  PlannerDialog* dialog = new PlannerDialog(this);
  wxString pageText;
  long page = 0;
  if (wxGetEnv("CELESTIAL_GUI_TEST_PAGE", &pageText)) pageText.ToLong(&page);
  dialog->SelectPageForIntegration(page < 0 ? 0 : static_cast<unsigned>(page));
  dialog->Show();
  dialog->Raise();
#ifdef CELESTIAL_PLANNER_INTEGRATION_TEST
  wxString waypointName;
  if (wxGetEnv("CELESTIAL_GUI_TEST_WAYPOINT", &waypointName) &&
      !waypointName.empty()) {
    dialog->ScheduleWaypointIntegration(waypointName);
  }
#endif
}

void CelestialNavigationDialog::OnAnalyze(wxCommandEvent&) {
  SightAnalysisDialog dialog(this);
  dialog.ShowModal();
}

long CelestialNavigationDialog::SelectedSightIndex() const {
#ifdef __OCPN__ANDROID__
  // Android cards carry selection in the shared sight model. The hidden
  // wxQt table must not own selection across task-page/modal transitions;
  // chart actions and analysis use the identity displayed by the cards.
  for (size_t i = 0; i < m_Sights.size(); ++i)
    if (m_Sights[i].IsSelected()) return static_cast<long>(i);
  return -1;
#else
  return m_lSights->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
#endif
}

const Sight* CelestialNavigationDialog::GetSelectedSight() const {
  const long selected = SelectedSightIndex();
  if (selected < 0 || static_cast<size_t>(selected) >= m_Sights.size())
    return nullptr;
  return &m_Sights[selected];
}

bool CelestialNavigationDialog::GetLastFix(double* latitude,
                                           double* longitude,
                                           wxDateTime* calculatedUtc,
                                           wxDateTime* epochUtc) const {
  if (!m_hasLastFix || !latitude || !longitude) return false;
  *latitude = m_lastFixLatitude;
  *longitude = m_lastFixLongitude;
  if (calculatedUtc) *calculatedUtc = m_lastFixCalculatedUtc;
  if (epochUtc) *epochUtc = m_lastFixEpochUtc;
  return true;
}

void CelestialNavigationDialog::SetLastFix(double latitude, double longitude,
                                          const wxDateTime& epochUtc) {
  m_hasLastFix = std::isfinite(latitude) && std::isfinite(longitude);
  m_lastFixLatitude = latitude;
  m_lastFixLongitude = longitude;
  m_lastFixCalculatedUtc = wxDateTime::UNow();
  m_lastFixEpochUtc = epochUtc;
}

void CelestialNavigationDialog::CreatePlannedSight(const wxString& body,
                                                   const wxDateTime& utc,
                                                   double drLat,
                                                   double drLon) {
  Sight sight(Sight::ALTITUDE, body, Sight::LOWER,
              UtcDateTime::FromInstant(utc), 0, 0, 1);
  sight.m_DRBoatPosition = false;
  sight.m_DRLat = drLat;
  sight.m_DRLon = drLon;
  wxDateTime markedUtc;
  GetMarkedUtc(&markedUtc);
  SightDialog dialog(this, sight, m_ClockCorrection, markedUtc,
                     SightDialog::Mode::Create);
  dialog.ShowModal();
  if (!dialog.Accepted()) return;
  dialog.Recompute();
  if (sight.m_bVisible) {
    sight.RebuildPolygons();
  }
  for (Sight& existing : m_Sights) existing.SetSelected(false);
  sight.SetSelected(true);
  m_Sights.push_back(std::move(sight));
  RebuildList();
  RequestRefresh(GetParent());
}

void CelestialNavigationDialog::RunEclipseIntegrationScenario() {
  wxCommandEvent command;
  OnEclipse(command);
  if (m_eclipseDialog) m_eclipseDialog->RunIntegrationScenario2027();
}

bool CelestialNavigationDialog::RenderEclipse(piDC* dc,
                                              PlugIn_ViewPort* viewport) {
  return m_eclipseDialog && m_eclipseDialog->Render(dc, viewport);
}

bool CelestialNavigationDialog::RenderCoastal(piDC* dc,
                                              PlugIn_ViewPort* viewport) {
  return m_coastalDialog && m_coastalDialog->Render(dc, viewport);
}

void CelestialNavigationDialog::OnDuplicate(wxCommandEvent& event) {
  long selectedIndex = SelectedSightIndex();
  if (selectedIndex < 0) return;

  Sight& s = m_Sights[selectedIndex];
  s.SetSelected(false);
  Sight ns(s);
  ns.SetSelected(true);
  if (ns.m_bVisible) {
    ns.RebuildPolygons();
  }
  m_Sights.push_back(std::move(ns));
  RebuildList();
  RequestRefresh(GetParent());
}

void CelestialNavigationDialog::OnEdit() {
  // Manipulate selectedIndex sight/track
  long selectedIndex = SelectedSightIndex();
  if (selectedIndex < 0) return;

  Sight& s = m_Sights[selectedIndex];
  Sight originalsight = s; /* in case of cancel */

  if (s.m_Type == Sight::HORIZON) {
    HorizonEventDialog dialog(this, s, m_ClockCorrection,
                              CurrentTimeCaptureSummary(),
                              HorizonEventDialog::Mode::Edit);
#ifdef __OCPN__ANDROID__
    if (celestial_android::ModalResult(dialog) == wxID_OK) {
#else
    if (dialog.ShowModal() == wxID_OK) {
#endif
      s.Recompute(m_ClockCorrection);
      if (s.m_bVisible) s.RebuildPolygons();
      UpdateSight(selectedIndex);
      RebuildList();
    } else {
      m_Sights[selectedIndex] = originalsight;
    }
    RequestRefresh(GetParent());
    return;
  }

  wxDateTime markedUtc;
  GetMarkedUtc(&markedUtc);
  SightDialog dialog(this, s, m_ClockCorrection, markedUtc,
                     SightDialog::Mode::Edit);

  dialog.ShowModal();
  if (dialog.Accepted()) {
    dialog.Recompute();
    if (s.m_bVisible) {
      s.RebuildPolygons();
    }
    UpdateSight(selectedIndex);
    RebuildList();
  } else
    m_Sights[selectedIndex] = originalsight;

  RequestRefresh(GetParent());
}

void CelestialNavigationDialog::OnDelete(wxCommandEvent& event) {
  // Delete selectedIndex sight/track
  long selectedIndex = SelectedSightIndex();
  if (selectedIndex < 0) return;

  m_lSights->DeleteItem(selectedIndex);
  m_Sights.erase(m_Sights.begin() + selectedIndex);
  if ((selectedIndex >= m_lSights->GetItemCount()) && (selectedIndex > 0))
    selectedIndex--;
  if (m_lSights->GetItemCount() > 0) {
    m_Sights[selectedIndex].SetSelected(true);
    m_lSights->SetItemState(selectedIndex, wxLIST_STATE_SELECTED,
                            wxLIST_STATE_SELECTED);
  }
  SaveXML();
  RequestRefresh(GetParent());
#ifdef __OCPN__ANDROID__
  UpdateButtons();
  UpdateFix();
  RefreshAndroidCards();
#endif
}

void CelestialNavigationDialog::OnDeleteAll(wxCommandEvent& event) {
  CelestialMessageDialog mdlg(this, _("Are you sure you want to delete all sights?"),
                       _("Celestial Navigation"), wxYES_NO);
  if (mdlg.ShowModal() == wxID_YES) {
    m_lSights->DeleteAllItems();
    m_Sights.clear();
    SaveXML();
    RequestRefresh(GetParent());
#ifdef __OCPN__ANDROID__
    UpdateButtons();
    UpdateFix();
    RefreshAndroidCards();
#endif
  }
}

void CelestialNavigationDialog::OnFix(wxCommandEvent& event) {
  if (m_FixDialog == NULL) {
    m_FixDialog = new FixDialog(this);
    m_FixDialog->Update(m_ClockCorrection);
    RequestRefresh(GetParent()->GetParent());
  }
#ifdef __OCPN__ANDROID__
  m_FixDialog->Update(m_ClockCorrection);
#endif
  m_FixDialog->Show();
#ifdef __OCPN__ANDROID__
  m_FixDialog->FocusStartingDr();
#endif
  m_FixDialog->Raise();
}

void CelestialNavigationDialog::OnFixClose() {
  m_FixDialog->Hide();
#ifndef __OCPN__ANDROID__
  m_FixDialog->Destroy();
  m_FixDialog = NULL;
#else
  RequestRefresh(GetParent());
#endif
}

void CelestialNavigationDialog::OnDRShift(wxCommandEvent& event) {
#if 0
    DRShiftDialog dialog;
    if(dialog.ShowModel() == wxID_OK) {
        double shiftnm, shiftbearing;
        dialog.m_tShiftNm->GetValue().ToDouble(&shiftnm);
        dialog.m_tShiftBearing->GetValue().ToDouble(&shiftbearing);
        bool MagneticShiftBearing = dialog.m_cbMagneticShiftBearing->GetValue();

        for (std::list<Sight*>::iterator it = m_SightList.begin(); it != m_SightList.end(); it++) {
            Sight *s = *it;
            if(!s->IsVisible())
                continue;

            if(s->m_bMagneticShiftBearing != MagneticShiftBearing
        }
    }
#endif
}

void CelestialNavigationDialog::OnClockOffset(wxCommandEvent& event) {
  m_ClockCorrectionDialog = new ClockCorrectionDialog(this, m_ClockCorrection);
  m_ClockCorrectionDialog->ShowModal();
  if (m_ClockCorrectionDialog->GetReturnCode() == wxID_OK) {
    ApplyClockCorrection(
        m_ClockCorrectionDialog->m_sClockCorrection->GetValue());
  }
  m_ClockCorrectionDialog->Destroy();
  m_ClockCorrectionDialog = NULL;
}

void CelestialNavigationDialog::ApplyClockCorrection(int correction_seconds) {
  m_ClockCorrection = correction_seconds;
  for (Sight& sight : m_Sights) {
    sight.Recompute(m_ClockCorrection);
    if (sight.m_bVisible) sight.RebuildPolygons();
  }
  UpdateSights();
  SaveXML();
  UpdateTimeIntegrityPanel();
  RequestRefresh(GetParent());
}

bool CelestialNavigationDialog::SaveLunarSolution(LunarSolutionRecord record) {
  if (!std::isfinite(record.TotalCorrection()) || record.inputs.empty())
    return false;
#ifdef __OCPN__ANDROID__
  wxDialog name(this, wxID_ANY, _("Save lunar solution"));
  auto* layout = new wxBoxSizer(wxVERTICAL);
  layout->Add(new wxStaticText(&name, wxID_ANY,
      _("Name this watch/session. Saving preserves an input snapshot and a "
        "derived solution; no sight times or global clock correction change.")),
      0, wxEXPAND | wxALL, 12);
  layout->Add(new wxStaticText(&name, wxID_ANY, _("Watch/session name")),
      0, wxEXPAND | wxALL, 12);
  auto* field = new wxTextCtrl(&name, wxID_ANY, record.reference_time);
  layout->Add(field, 0, wxEXPAND | wxALL, 12);
  auto* error = new wxStaticText(&name, wxID_ANY, wxEmptyString);
  layout->Add(error, 0, wxEXPAND | wxALL, 12);
  auto* save = new wxButton(&name, wxID_OK, _("Save lunar solution"));
  save->GetHandle()->setProperty("cnActionText", "Save lunar solution");
  save->Bind(wxEVT_BUTTON, [&](wxCommandEvent&) {
    wxString value = field->GetValue();
    if (value.Trim().Trim(false).empty()) {
      error->SetLabel(_("Enter a watch/session name."));
      celestial_android::LayoutScrolls(&name);
      return;
    }
    name.EndModal(wxID_OK);
  });
  layout->Add(save, 0, wxEXPAND | wxALL, 12);
  name.SetSizer(layout);
  if (celestial_android::ModalResult(name) != wxID_OK) return false;
  record.name = field->GetValue();
#else
  wxTextEntryDialog name(
      this,
      _("Name this watch/session. Saving preserves an input snapshot and a "
        "derived solution; no sight times or global clock correction change."),
      _("Save lunar solution"), record.reference_time);
  if (name.ShowModal() != wxID_OK) return false;
  record.name = name.GetValue();
#endif
  record.created_utc =
      UtcDateTime::FormatUtc(UtcDateTime::Now(), "%Y-%m-%d %H:%M:%S UTC");
  m_lunarSolutions.push_back(record);
  if (!SaveXML()) {
    m_lunarSolutions.pop_back();
    return false;
  }
  return true;
}

void CelestialNavigationDialog::ShowLunarSolutions(wxWindow* parent) {
  wxDialog dialog(parent, wxID_ANY, _("Saved lunar solutions"),
                  wxDefaultPosition, wxSize(880, 650),
                  wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
  auto* layout = new wxBoxSizer(wxVERTICAL);
  auto* choice = new wxChoice(&dialog, wxID_ANY);
  for (const auto& record : m_lunarSolutions) choice->Append(record.Summary());
  layout->Add(choice, 0, wxALL | wxEXPAND, 8);
  auto* details =
      new wxTextCtrl(&dialog, wxID_ANY, wxEmptyString, wxDefaultPosition,
                     wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxHSCROLL);
  layout->Add(details, 1, wxALL | wxEXPAND, 8);
  auto update = [this, choice, details]() {
    const int selected = choice->GetSelection();
    details->SetValue(selected == wxNOT_FOUND
                          ? _("No lunar solutions saved yet.")
                          : m_lunarSolutions[selected].Details());
  };
  if (!m_lunarSolutions.empty())
    choice->SetSelection(m_lunarSolutions.size() - 1);
  update();
  choice->Bind(wxEVT_CHOICE, [update](wxCommandEvent&) { update(); });
  auto* buttons = new wxBoxSizer(wxHORIZONTAL);
  auto* copy = new wxButton(&dialog, wxID_ANY, _("Copy report"));
  copy->Bind(wxEVT_BUTTON, [details](wxCommandEvent&) {
#ifdef __OCPN__ANDROID__
    celestial_android::CopyText(details->GetValue());
#else
    if (wxTheClipboard->Open()) {
      wxTheClipboard->SetData(new wxTextDataObject(details->GetValue()));
      wxTheClipboard->Close();
    }
#endif
  });
  buttons->Add(copy, 0, wxALL, 8);
  auto* close = new wxButton(&dialog, wxID_OK, _("Close"));
#ifdef __OCPN__ANDROID__
  // POBsoft (1985-2026): wxQt gives standard IDs native captions; this report
  // viewer has no save action. Preserve its explicit read-only Close intent.
  close->GetHandle()->setProperty("cnActionText", "Close");
#endif
  buttons->Add(close, 0, wxALL, 8);
  layout->Add(buttons, 0, wxALIGN_RIGHT);
  dialog.SetSizer(layout);
#ifdef __OCPN__ANDROID__
  dialog.GetHandle()->setProperty("cnDocumentSurface", true);
  celestial_android::Decorate(&dialog, dialog.GetTitle());
  CN_StyleAndroidControls(&dialog);
#endif
  dialog.ShowModal();
}

void CelestialNavigationDialog::OnDocumentation(wxCommandEvent& event) {
  ShowBundledHtmlHelp(this, _("Celestial Navigation Documentation"),
                      _T("Celestial_Navigation_Information.html"));
}

void CelestialNavigationDialog::OnPracticalGuide(wxCommandEvent&) {
  if (!OpenBundledDocumentExternally(_T("Practical_Guide.pdf")))
    CelestialMessageBox(_("The How to Guide PDF could not be opened. Check the installed guide and PDF viewer."),
        _("How to Guide"), wxOK | wxICON_ERROR, this);
}
void CelestialNavigationDialog::OnPracticalGuideHtml(wxCommandEvent&) {
  ShowBundledHtmlHelp(this, _("How to Guide"), _T("Practical_Guide.html"));
}

void CelestialNavigationDialog::OnPdfDocumentation(wxCommandEvent& event) {
  if (!OpenBundledDocumentExternally(
          _T("Celestial_Navigation_Manual_v2.pdf"))) {
    ShowBundledHtmlHelp(this, _("Celestial Navigation Documentation"),
                        _T("Celestial_Navigation_Information.html"));
  }
}

void CelestialNavigationDialog::OnChartDisplay(wxCommandEvent&) {
  wxDialog dialog(this, wxID_ANY, _("Chart sight display"));
  auto* layout = new wxBoxSizer(wxVERTICAL);
  auto* explanation = new wxStaticText(&dialog, wxID_ANY,
      _("These chart-wide rendering controls do not change individual "
        "sights or their saved colours and transparency."));
#ifndef __OCPN__ANDROID__
  // Fit to the controls, rather than the full explanatory sentence. Android
  // wraps labels to its touch surface's available width during decoration.
  explanation->Wrap(dialog.ConvertDialogToPixels(wxSize(190, 0)).x);
#endif
  layout->Add(explanation, 0, wxALL, 6);
  layout->Add(new wxStaticText(&dialog, wxID_ANY, _("Nominal line width (mm)")),
              0, wxALL, 6);
  auto* width = new wxSpinCtrlDouble(&dialog, wxID_ANY, wxEmptyString,
      wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0.2, 2.0,
      m_chartStyle.lineWidthMm, 0.1);
  width->SetDigits(1);
  layout->Add(width, 0, wxLEFT | wxRIGHT | wxBOTTOM, 6);
  auto* halo = new wxCheckBox(&dialog, wxID_ANY, _("Contrasting outline"));
  halo->SetValue(m_chartStyle.contrastHalo);
  layout->Add(halo, 0, wxALL, 6);
  layout->Add(new wxStaticText(&dialog, wxID_ANY,
      _("Uncertainty shading (% of sight opacity)")), 0, wxALL, 6);
  auto* opacity = new wxSpinCtrl(&dialog, wxID_ANY, wxEmptyString,
      wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100,
      m_chartStyle.bandOpacityPercent);
  layout->Add(opacity, 0, wxLEFT | wxRIGHT | wxBOTTOM, 6);
  auto* hover = new wxCheckBox(&dialog, wxID_ANY, _("Show body and UTC near chart cursor"));
  hover->SetValue(m_chartStyle.hoverLabels);
  layout->Add(hover, 0, wxALL, 6);
  layout->Add(dialog.CreateButtonSizer(wxOK | wxCANCEL), 0, wxALL | wxALIGN_RIGHT, 8);
  dialog.SetSizerAndFit(layout);
#ifdef __OCPN__ANDROID__
  if (celestial_android::ModalResult(dialog) != wxID_OK) return;
#else
  if (dialog.ShowModal() != wxID_OK) return;
#endif
  m_chartStyle.lineWidthMm = width->GetValue();
  m_chartStyle.bandOpacityPercent = opacity->GetValue();
  m_chartStyle.contrastHalo = halo->GetValue();
  m_chartStyle.hoverLabels = hover->GetValue();
  auto* config = GetOCPNConfigObject();
  config->SetPath("/PlugIns/CelestialNavigation");
  config->Write("ChartLineWidthMm", m_chartStyle.lineWidthMm);
  config->Write("ChartBandOpacity", m_chartStyle.bandOpacityPercent);
  config->Write("ChartContrastHalo", m_chartStyle.contrastHalo);
  config->Write("ChartHoverLabels", m_chartStyle.hoverLabels);
  RequestRefresh(GetOCPNCanvasWindow());
}

void CelestialNavigationDialog::OnHide(wxCommandEvent& event) {
  if (m_tbHide->GetValue()) {
    m_tbHide->SetLabel(_("Show sight log"));
    m_fullSize = GetSize();
    m_lSights->Hide();
    Layout();
    Fit();
  } else {
    m_tbHide->SetLabel(_("Hide sight log"));
    m_lSights->Show();
    Layout();
    Fit();
    SetSize(m_fullSize);
  }
}

void CelestialNavigationDialog::OnClose(wxCloseEvent& event) {
  m_Plugin->OnDialogClose();
}

void CelestialNavigationDialog::OnSightListLeftDown(wxMouseEvent& event) {
  wxPoint pos = event.GetPosition();
  int flags = 0;
  long clicked_index = m_lSights->HitTest(pos, flags);

  //    Clicking Visibility column?
  if (clicked_index > -1 && event.GetX() < m_lSights->GetColumnWidth(0)) {
    // Process the clicked item
    Sight& sight = m_Sights[clicked_index];
    sight.SetVisible(!sight.IsVisible());
    m_lSights->SetItemImage(clicked_index, sight.IsVisible() ? 0 : -1);

    if (sight.IsVisible() && !sight.IsCalculated()) {
      sight.Recompute(m_ClockCorrection);
      sight.RebuildPolygons();
    }

    UpdateFix();
    SaveXML();
    RequestRefresh(GetParent());
  }

  // Allow wx to process...
  event.Skip();
}

void CelestialNavigationDialog::OnSightSelected(wxListEvent& event) {
#ifdef __OCPN__ANDROID__
  // The hidden desktop table is a compatibility view, not the selection owner.
  // Qt focus/modal transitions can emit its selection events asynchronously
  // after a card has set the model selection. Never let those events undo it.
  return;
#else
  long selectedIndex =
      m_lSights->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
  if (selectedIndex < 0) return;

  for (Sight& s : m_Sights) s.SetSelected(false);
  m_Sights[selectedIndex].SetSelected(true);
  UpdateButtons();
#endif
}

void CelestialNavigationDialog::OnColumnHeaderClick(wxListEvent& event) {
  if (m_sortCol != event.m_col)
    m_bSortAsc = false;
  else
    m_bSortAsc = !m_bSortAsc;
  m_sortCol = event.m_col;
  RebuildList();
}
