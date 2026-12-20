#include "PlatformMessageBox.h"
#ifdef __OCPN__ANDROID__
#include "AndroidJob.h"
#include "AndroidColourEntry.h"
#endif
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
#include <wx/listimpl.cpp>  // toh, 2009.02.22
#include "wx/notebook.h"
#include "wx/datetime.h"
#include "wx/colordlg.h"
#include "wx/fileconf.h"
#include "wx/timectrl.h"

#include "OcpnApiCompat.h"

#include "Sight.h"
#include "SightPalette.h"
#include "SightDialog.h"
#include "NauticalTimeCtrl.h"
#include "UtcDateTime.h"
#include "FindBodyDialog.h"
#include "LunarResultsDialog.h"
#include "celestial_navigation_pi.h"
#include "geodesic.h"
#include "BodyCatalog.h"
#include "DialogGeometry.h"
#include "HtmlHelp.h"
#include "NavigationUIUtils.h"

#include <algorithm>
#ifdef __OCPN__ANDROID__
#include <limits>
#endif

#ifdef __OCPN__ANDROID__
#include <wx/qt/private/wxQtGesture.h>
#include "AndroidSurface.h"
#endif

namespace {
inline double ReadSightAngle(const wxString& text) {
#ifdef __OCPN__ANDROID__
  return celestial_android::AngleTextValue(text);
#else
  return fromDMM_Plugin(text);
#endif
}
}

SightDialog::SightDialog(wxWindow* parent, Sight& s, int clock_offset,
                         const wxDateTime& markedUtc, Mode mode)
    : SightDialogBase(parent),
      m_Sight(s),
      m_clock_offset(clock_offset),
      m_breadytorecompute(false),
      m_lunarBodyDistanceContact(nullptr),
      m_lunarMoonAltitudeUncertainty(nullptr),
      m_lunarBodyAltitudeUncertainty(nullptr),
      m_lunarTimingBox(nullptr),
      m_lunarSeparateTimes(nullptr),
      m_lunarMoonTime(nullptr),
      m_lunarBodyTime(nullptr),
      m_lunarTimeBasis(nullptr),
      m_lunarMovingObserver(nullptr),
      m_lunarCourseTrue(nullptr),
      m_lunarSpeedKnots(nullptr) {
  for (const auto& body : BodyCatalog::All()) m_cBody->Append(body.name);

  m_cBody->SetSelection(0);

  //    SetColorScheme((ColorScheme)0);

  GetSizer()->SetSizeHints(this);

  m_sdbSizer1OK->SetLabel(mode == Mode::Create ? _("Create Sight")
                                               : _("Save Changes"));
  m_sdbSizer1OK->SetDefault();
  m_sdbSizer1->Layout();
  SetAffirmativeId(wxID_OK);
  SetEscapeId(wxID_CANCEL);

  m_cType->SetSelection(m_Sight.m_Type);

  if (mode == Mode::Create && m_Sight.m_DRBoatPosition) {
    celestial_navigation_pi_BoatPos(m_Sight.m_DRLat, m_Sight.m_DRLon);
  }

  m_cbMagneticAzimuth->Enable(m_cType->GetSelection() == AZIMUTH);
  m_cLimb->Enable(m_cType->GetSelection() == ALTITUDE);

  int index = m_cBody->FindString(m_Sight.m_Body);
  if (index != wxNOT_FOUND) m_cBody->SetSelection(index);

  m_cLimb->SetSelection((int)m_Sight.m_BodyLimb);
  m_Calendar->SetDate(UtcDateTime::CalendarDate(m_Sight.m_DateTime));

  m_sHours->SetValue(UtcDateTime::FormatRecordedFields(m_Sight.m_DateTime, "%H"));
  m_sMinutes->SetValue(UtcDateTime::FormatRecordedFields(m_Sight.m_DateTime, "%M"));
  m_sSeconds->SetValue(UtcDateTime::FormatRecordedFields(m_Sight.m_DateTime, "%S"));

  // Set the range before loading a saved value. The generated control used
  // to start with a 10800-second maximum, silently clamping wider lunar
  // search spans before the range was expanded later in this constructor.
  m_sCertaintySeconds->SetRange(0, 172800);
  m_sCertaintySeconds->SetValue(m_Sight.m_TimeCertainty);

  m_sTransparency->SetValue(m_Sight.m_Colour.Alpha());
  m_tEyeHeight->SetValue(wxString::Format(_T("%.2f"), m_Sight.m_EyeHeight));
  m_tTemperature->SetValue(wxString::Format(_T("%.1f"), m_Sight.m_Temperature));
  m_tPressure->SetValue(wxString::Format(_T("%.2f"), m_Sight.m_Pressure));
  m_tIndexError->SetValue(wxString::Format(_T("%.5f"), m_Sight.m_IndexError));
  wxBoxSizer* remarksRow = new wxBoxSizer(wxHORIZONTAL);
  remarksRow->Add(new wxStaticText(m_panel8, wxID_ANY, _("Remarks")), 0,
                  wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
  m_remarks = new wxTextCtrl(m_panel8, wxID_ANY, m_Sight.m_Remarks);
  m_remarks->SetName("SightRemarks");
  remarksRow->Add(m_remarks, 1, wxEXPAND);
  // The generated one-column flex grid does not grow its column. Wrap it so
  // Remarks spans the notebook page instead of the parameter grid's minimum.
  auto* parameterSizer = m_panel8->GetSizer();
  m_panel8->SetSizer(nullptr, false);
  auto* parameters = new wxBoxSizer(wxVERTICAL);
  parameters->Add(parameterSizer, 0, wxEXPAND);
  parameters->Add(remarksRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
  m_panel8->SetSizer(parameters);
  m_remarks->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
    MarkDirty();
    m_Sight.m_Remarks = m_remarks->GetValue();
  });
  m_cbDipShort->SetValue(m_Sight.m_DipShort);
  m_tDipShortDistance->SetValue(
      wxString::Format(_T("%.4f"), m_Sight.m_DipShortDistance));
  m_cbArtificialHorizon->SetValue(m_Sight.m_ArtificialHorizon);
  m_cbBubbleHorizon->SetValue(m_Sight.UsesBubbleHorizon());
  // The natural horizon is represented by clearing all three choices.
  for (auto* choice : {m_cbDipShort, m_cbArtificialHorizon, m_cbBubbleHorizon}) {
    choice->Bind(wxEVT_CHECKBOX, [this, choice](wxCommandEvent&) {
      MarkDirty();
      if (choice->GetValue()) {
        m_cbDipShort->SetValue(choice == m_cbDipShort);
        m_cbArtificialHorizon->SetValue(choice == m_cbArtificialHorizon);
        m_cbBubbleHorizon->SetValue(choice == m_cbBubbleHorizon);
      }
      UpdateSight();
    });
  }
  m_tDipShortDistance->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
    MarkDirty();
    UpdateSight();
  });

  m_tShiftNm->SetValue(wxString::Format(_T("%.2f"), m_Sight.m_ShiftNm));
  m_tShiftBearing->SetValue(
      wxString::Format(_T("%.2f"), m_Sight.m_ShiftBearing));
  m_cbMagneticShiftBearing->SetValue(m_Sight.m_bMagneticShiftBearing);

  m_tMeasurement->SetValue(toSDMM_PlugIn(0, m_Sight.m_Measurement, true));
  m_tMeasurementCertainty->SetValue(
      wxString::Format(_T("%.2f"), m_Sight.m_MeasurementCertainty));
  m_cbMagneticAzimuth->SetValue(m_Sight.m_bMagneticNorth);
  m_cbMagneticAzimuth->SetToolTip(
      _("Bearing is relative to magnetic north. Correct a raw compass bearing "
        "for compass deviation before entry."));
  m_ColourPicker->SetColour(wxColour(m_Sight.m_Colour.Red(),
                                     m_Sight.m_Colour.Green(),
                                     m_Sight.m_Colour.Blue()));
  auto* colourSizer = m_ColourPicker->GetContainingSizer();
  auto* colourControls = new wxBoxSizer(wxVERTICAL);
  size_t colourIndex = 0;
  while (colourSizer->GetItem(colourIndex)->GetWindow() != m_ColourPicker)
    ++colourIndex;
  colourSizer->Detach(m_ColourPicker);
  colourSizer->Insert(colourIndex, colourControls, 0, wxALL | wxEXPAND, 5);
  m_colourPalette = new wxChoice(m_ColourPicker->GetParent(), wxID_ANY);
  for (const auto& colour : SightPalette())
    m_colourPalette->Append(wxGetTranslation(colour.name));
  m_colourPalette->Append(_("Custom"));
  colourControls->Add(m_colourPalette, 0, wxEXPAND | wxBOTTOM, 4);
  colourControls->Add(m_ColourPicker, 0, wxEXPAND);
  m_ColourPicker->SetToolTip(_("Choose any custom colour; existing colours are preserved."));
  UpdateColourChoice();
  m_colourPalette->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
    const int selection = m_colourPalette->GetSelection();
    if (selection >= 0 && size_t(selection) < SightPalette().size()) {
      m_Sight.m_ColourName = wxGetTranslation(SightPalette()[selection].name);
      m_ColourPicker->SetColour(SightPalette()[selection].Colour());
      MarkDirty();
      UpdateSight();
    } else {
      // The native picker below remains the custom-colour editor.
      m_ColourPicker->SetFocus();
    }
  });

#ifdef __OCPN__ANDROID__
  m_tLunarMoonAltitude->ChangeValue(celestial_android::NumberText(m_Sight.m_LunarMoonAltitude));
#else
  m_tLunarMoonAltitude->SetValue(
      toSDMM_PlugIn(0, m_Sight.m_LunarMoonAltitude, true));
#endif
  m_cLunarMoonLimb->SetSelection((int)m_Sight.m_LunarMoonLimb);
#ifdef __OCPN__ANDROID__
  m_tLunarBodyAltitude->ChangeValue(celestial_android::NumberText(m_Sight.m_LunarBodyAltitude));
#else
  m_tLunarBodyAltitude->SetValue(
      toSDMM_PlugIn(0, m_Sight.m_LunarBodyAltitude, true));
#endif
  m_cLunarMoonLimb->SetSelection((int)m_Sight.m_LunarMoonLimb);
  m_cLunarBodyLimb->SetSelection((int)m_Sight.m_LunarBodyLimb);

  wxSizer* moonGrid = m_cLunarMoonLimb->GetContainingSizer();
  // The generated altitude grid has three columns and only two limb cells.
  // Finish that row before adding the uncertainty label and controls.
  moonGrid->AddSpacer(1);
  moonGrid->Add(new wxStaticText(m_cLunarMoonLimb->GetParent(), wxID_ANY,
                                 _("Altitude uncertainty")),
                0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
  m_lunarMoonAltitudeUncertainty = new wxTextCtrl(
      m_cLunarMoonLimb->GetParent(), wxID_ANY,
      wxString::Format("%.2f", m_Sight.m_LunarMoonAltitudeUncertainty),
      wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
  moonGrid->Add(m_lunarMoonAltitudeUncertainty, 0, wxALL, 5);
  moonGrid->Add(new wxStaticText(m_cLunarMoonLimb->GetParent(), wxID_ANY,
                                 _("arcmin (1-sigma)")),
                0, wxALIGN_CENTER_VERTICAL | wxALL, 5);

  wxSizer* bodyGrid = m_cLunarBodyLimb->GetContainingSizer();
  bodyGrid->AddSpacer(1);
  bodyGrid->Add(new wxStaticText(m_cLunarBodyLimb->GetParent(), wxID_ANY,
                                 _("Distance contact")),
                0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
  wxArrayString distanceContacts;
  distanceContacts.Add(_("Near limb"));
  distanceContacts.Add(_("Centre"));
  distanceContacts.Add(_("Far limb"));
  m_lunarBodyDistanceContact = new wxChoice(
      m_cLunarBodyLimb->GetParent(), wxID_ANY, wxDefaultPosition,
      wxDefaultSize, distanceContacts);
  m_lunarBodyDistanceContact->SetSelection(
      static_cast<int>(m_Sight.m_LunarBodyDistanceLimb));
  bodyGrid->Add(m_lunarBodyDistanceContact, 0, wxALL, 5);
  bodyGrid->AddSpacer(1);
  bodyGrid->Add(new wxStaticText(m_cLunarBodyLimb->GetParent(), wxID_ANY,
                                 _("Altitude uncertainty")),
                0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
  m_lunarBodyAltitudeUncertainty = new wxTextCtrl(
      m_cLunarBodyLimb->GetParent(), wxID_ANY,
      wxString::Format("%.2f", m_Sight.m_LunarBodyAltitudeUncertainty),
      wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
  bodyGrid->Add(m_lunarBodyAltitudeUncertainty, 0, wxALL, 5);
  bodyGrid->Add(new wxStaticText(m_cLunarBodyLimb->GetParent(), wxID_ANY,
                                 _("arcmin (1-sigma)")),
                0, wxALIGN_CENTER_VERTICAL | wxALL, 5);

  m_lunarBodyDistanceContact->Bind(wxEVT_CHOICE,
                                   [this](wxCommandEvent&) {
                                     MarkDirty();
                                     UpdateSight();
                                   });
  m_lunarMoonAltitudeUncertainty->Bind(
      wxEVT_TEXT, [this](wxCommandEvent&) {
        MarkDirty();
        UpdateSight();
      });
  m_lunarBodyAltitudeUncertainty->Bind(
      wxEVT_TEXT, [this](wxCommandEvent&) {
        MarkDirty();
        UpdateSight();
      });

  m_lunarTimingBox = new wxStaticBoxSizer(
      wxVERTICAL, m_panel2, _("Sequential lunar observation"));
  m_lunarTimeBasis = new wxChoice(m_lunarTimingBox->GetStaticBox(), wxID_ANY);
  m_lunarTimeBasis->Append(_("Entered times: nominal UTC"));
  m_lunarTimeBasis->Append(_("Entered times: recorded watch readings"));
  m_lunarTimeBasis->SetSelection(m_Sight.m_LunarTimeIsWatch ? 1 : 0);
  m_lunarTimingBox->Add(m_lunarTimeBasis, 0, wxALL | wxEXPAND, 5);
  auto* basisNote =
      new wxStaticText(m_lunarTimingBox->GetStaticBox(), wxID_ANY,
                       _("All readings use the same time basis. Existing "
                         "manual Clock Offset is added once. "
                         "Results can check that UTC or solve an additional "
                         "correction without changing the readings."));
  basisNote->Wrap(540);
  m_lunarTimingBox->Add(basisNote, 0, wxALL | wxEXPAND, 5);
  m_lunarTimeBasis->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
    MarkDirty();
    UpdateSight();
  });
  m_lunarSeparateTimes =
      new wxCheckBox(m_lunarTimingBox->GetStaticBox(), wxID_ANY,
                     _("The three angles were recorded at different times"));
  m_lunarSeparateTimes->SetValue(m_Sight.m_LunarSeparateTimes);
  m_lunarTimingBox->Add(m_lunarSeparateTimes, 0, wxALL, 5);
  wxFlexGridSizer* timingGrid = new wxFlexGridSizer(0, 2, 5, 8);
  timingGrid->AddGrowableCol(1, 1);
  timingGrid->Add(new wxStaticText(m_lunarTimingBox->GetStaticBox(), wxID_ANY,
                                   _("Lunar distance recorded time")),
                  0, wxALIGN_CENTER_VERTICAL);
  timingGrid->Add(new wxStaticText(
                      m_lunarTimingBox->GetStaticBox(), wxID_ANY,
                      _("Use the date/time controls above (reference epoch)")),
                  0, wxALIGN_CENTER_VERTICAL);
  timingGrid->Add(new wxStaticText(m_lunarTimingBox->GetStaticBox(), wxID_ANY,
                                   _("Moon altitude recorded time (24 h)")),
                  0, wxALIGN_CENTER_VERTICAL);
  m_lunarMoonTime = new NauticalTimeCtrl(
      m_lunarTimingBox->GetStaticBox(), wxID_ANY,
      m_Sight.m_DateTime +
          wxTimeSpan::Milliseconds(static_cast<long long>(std::llround(1000.0 * m_Sight.m_LunarMoonTimeOffsetSeconds))));
  timingGrid->Add(m_lunarMoonTime, 1, wxEXPAND);
  timingGrid->Add(new wxStaticText(m_lunarTimingBox->GetStaticBox(), wxID_ANY,
                                   _("Body altitude recorded time (24 h)")),
                  0, wxALIGN_CENTER_VERTICAL);
  m_lunarBodyTime = new NauticalTimeCtrl(
      m_lunarTimingBox->GetStaticBox(), wxID_ANY,
      m_Sight.m_DateTime +
          wxTimeSpan::Milliseconds(static_cast<long long>(std::llround(1000.0 * m_Sight.m_LunarBodyTimeOffsetSeconds))));
  timingGrid->Add(m_lunarBodyTime, 1, wxEXPAND);
  m_lunarTimingBox->Add(timingGrid, 0, wxALL | wxEXPAND, 5);

  wxBoxSizer* motionRow = new wxBoxSizer(wxHORIZONTAL);
  m_lunarMovingObserver = new wxCheckBox(
      m_lunarTimingBox->GetStaticBox(), wxID_ANY,
      _("Advance vessel between readings"));
  m_lunarMovingObserver->SetValue(m_Sight.m_LunarMovingObserver);
  motionRow->Add(m_lunarMovingObserver, 0,
                 wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
  motionRow->Add(new wxStaticText(m_lunarTimingBox->GetStaticBox(), wxID_ANY,
                                  _("COG true")),
                 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
  m_lunarCourseTrue = new wxTextCtrl(
      m_lunarTimingBox->GetStaticBox(), wxID_ANY,
      wxString::Format("%.1f", m_Sight.m_LunarCourseTrue),
      wxDefaultPosition, wxSize(70, -1));
  motionRow->Add(m_lunarCourseTrue, 0, wxRIGHT, 10);
  motionRow->Add(new wxStaticText(m_lunarTimingBox->GetStaticBox(), wxID_ANY,
                                  _("SOG kn")),
                 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
  m_lunarSpeedKnots = new wxTextCtrl(
      m_lunarTimingBox->GetStaticBox(), wxID_ANY,
      wxString::Format("%.2f", m_Sight.m_LunarSpeedKnots),
      wxDefaultPosition, wxSize(70, -1));
  motionRow->Add(m_lunarSpeedKnots, 0);
  m_lunarTimingBox->Add(motionRow, 0, wxALL | wxEXPAND, 5);
  m_lunarTimingBox->GetStaticBox()->SetToolTip(
      _("The same unknown constant watch correction is applied to all three "
        "times. Times across midnight are interpreted as the nearest time "
        "within 12 hours of the lunar-distance reading."));
  m_panel2->GetSizer()->Add(m_lunarTimingBox, 0, wxALL | wxEXPAND, 5);
  m_lunarSeparateTimes->Bind(wxEVT_CHECKBOX,
                             [this](wxCommandEvent&) {
                               MarkDirty();
                               UpdateSight();
                             });
  m_lunarMovingObserver->Bind(wxEVT_CHECKBOX,
                              [this](wxCommandEvent&) {
                                MarkDirty();
                                UpdateSight();
                              });
  m_lunarMoonTime->Bind(wxEVT_TIME_CHANGED,
                        [this](wxDateEvent&) {
                          MarkDirty();
                          UpdateSight();
                        });
  m_lunarBodyTime->Bind(wxEVT_TIME_CHANGED,
                        [this](wxDateEvent&) {
                          MarkDirty();
                          UpdateSight();
                        });
  m_lunarCourseTrue->Bind(wxEVT_TEXT,
                          [this](wxCommandEvent&) {
                            MarkDirty();
                            UpdateSight();
                          });
  m_lunarSpeedKnots->Bind(wxEVT_TEXT,
                          [this](wxCommandEvent&) {
                            MarkDirty();
                            UpdateSight();
                          });
  UpdateLunarTimeControls();
  m_panel2->FitInside();
  if (m_Sight.m_Type == Sight::LUNAR && m_Sight.m_TimeCertainty <= 0.0) {
    m_Sight.m_TimeCertainty = 86400.0;
    m_sCertaintySeconds->SetValue(86400);
  }

  if (markedUtc.IsValid()) {
    wxButton* applyMarked = new wxButton(
        m_panel2, wxID_ANY,
        _("Use marked UTC: ") +
            UtcDateTime::FormatUtc(markedUtc, "%Y-%m-%d %H:%M:%S")
#ifdef __OCPN__ANDROID__
            + wxString::Format(".%03d UTC", markedUtc.GetMillisecond())
#endif
            );
    m_panel2->GetSizer()->Add(applyMarked, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
    applyMarked->Bind(wxEVT_BUTTON, [this, markedUtc](wxCommandEvent&) {
      MarkDirty();
      m_Calendar->SetDate(UtcDateTime::CalendarDate(markedUtc));
      m_sHours->SetValue(UtcDateTime::Fields(markedUtc).hour);
      m_sMinutes->SetValue(UtcDateTime::Fields(markedUtc).min);
      m_sSeconds->SetValue(UtcDateTime::Fields(markedUtc).sec);
#ifdef __OCPN__ANDROID__
      if (m_androidSeconds) m_androidSeconds->SetValue(UtcDateTime::Fields(markedUtc).sec + markedUtc.GetMillisecond() / 1000.0);
#endif
      UpdateSight();
    });
  }

  int x, y;
  GetTextExtent(_T("000° 00.0000'"), &x, &y);
  m_tMeasurement->SetSizeHints(x + 20, -1);
  m_tLunarMoonAltitude->SetSizeHints(x + 20, -1);
  m_tLunarBodyAltitude->SetSizeHints(x + 20, -1);

  // The generated base dialog computes its virtual size before the additional
  // lunar contact/uncertainty rows exist.  Refresh the scrolled Sight page so
  // every lunar control remains reachable even on a short display or when an
  // older, smaller persisted dialog size is restored.
  m_fgPanelSizer->Layout();
  m_panel1->FitInside();
  Layout();
#ifdef __OCPN__ANDROID__
  SetMinSize(wxSize(480, 360));
#else
  // Older profiles commonly retain the original narrow dialog width.  The
  // explicit three-reading lunar workflow needs enough horizontal room for
  // its labels and time pickers; keep it usable while still fitting smaller
  // laptop displays.
  const int minimum_width =
      std::max(480, std::min(720, wxGetDisplaySize().x - 40));
  SetMinSize(wxSize(minimum_width, 420));
  wxSize current_size = GetSize();
  if (current_size.x < minimum_width || current_size.y < 420) {
    current_size.x = std::max(current_size.x, minimum_width);
    current_size.y = std::max(current_size.y, 420);
    SetSize(current_size);
  }
#endif

#ifdef __OCPN__ANDROID__
#endif

#ifdef __OCPN__ANDROID__
  // Rename before Restore transforms the notebook into a native selector.
  const wxString sections[] = {_("Measurement"), _("Time (UTC)"), _("Motion"),
                               _("Display"), _("Corrections"), _("Calculations")};
  for (size_t i = 0; i < m_notebook1->GetPageCount() &&
                     i < sizeof(sections) / sizeof(sections[0]); ++i)
    m_notebook1->SetPageText(i, sections[i]);
  // POBsoft (1985-2026): one full-height read-only report owns its scrolling.
  m_tCalculations->SetEditable(false);
  m_panel81->GetHandle()->setProperty("cnNoPageScroll", true);
  m_panel81->GetSizer()->Clear(false);
  auto* reportSizer = new wxBoxSizer(wxVERTICAL);
  reportSizer->Add(m_tCalculations, 1, wxEXPAND | wxALL, 8);
  reportSizer->Add(m_bShowDefinitions, 0, wxEXPAND | wxALL, 8);
  m_panel81->SetSizer(reportSizer);
  celestial_android::AddColourEntry(m_ColourPicker, [this]() { MarkDirty(); Recompute(); });
  const auto alphaCaption = [this]() {
    m_staticText14->SetLabel(wxString::Format(_("Opacity: %d / 255 (0 transparent, 255 opaque)"),
                                             m_sTransparency->GetValue()));
  };
  CN_EnableAndroidSlider(m_sTransparency, [this, alphaCaption]() {
    alphaCaption(); MarkDirty(); Recompute();
  });
  alphaCaption();
  if (auto* heading = wxDynamicCast(m_staticText13->GetParent(), wxStaticBox))
    heading->SetLabel(_("Observation timing"));
#endif
  dialog_geometry::Restore(this, _T("Sight"), GetSize());
#ifdef __OCPN__ANDROID__
  m_staticText8->SetLabel(_("Angular uncertainty (arcminutes)"));
  celestial_android::AddAngleEntry(m_tMeasurement, 0, 0, 360);
  celestial_android::AddAngleEntry(m_tLunarMoonAltitude, 0, 0, 90);
  celestial_android::AddAngleEntry(m_tLunarBodyAltitude, 0, 0, 90);
  // Reopen every editable physical quantity without display rounding.
  const std::pair<wxTextCtrl*, double> precise[] = {
    {m_tMeasurement, m_Sight.m_Measurement}, {m_tMeasurementCertainty, m_Sight.m_MeasurementCertainty},
    {m_tLunarMoonAltitude, m_Sight.m_LunarMoonAltitude}, {m_tLunarBodyAltitude, m_Sight.m_LunarBodyAltitude},
    {m_lunarMoonAltitudeUncertainty, m_Sight.m_LunarMoonAltitudeUncertainty},
    {m_lunarBodyAltitudeUncertainty, m_Sight.m_LunarBodyAltitudeUncertainty},
    {m_tEyeHeight, m_Sight.m_EyeHeight}, {m_tTemperature, m_Sight.m_Temperature},
    {m_tPressure, m_Sight.m_Pressure}, {m_tIndexError, m_Sight.m_IndexError},
    {m_tDipShortDistance, m_Sight.m_DipShortDistance}, {m_tShiftNm, m_Sight.m_ShiftNm},
    {m_tShiftBearing, m_Sight.m_ShiftBearing}, {m_lunarCourseTrue, m_Sight.m_LunarCourseTrue},
    {m_lunarSpeedKnots, m_Sight.m_LunarSpeedKnots}
  };
  for (const auto& field : precise) field.first->ChangeValue(celestial_android::NumberText(field.second));
  // Keep the full recorded UTC precision; the generated desktop integer spin
  // remains hidden for compatibility with existing shared event handlers.
  m_sSeconds->Hide();
  auto* secondsSizer = m_sSeconds->GetContainingSizer();
  secondsSizer->Clear(false);
  m_staticText9->Hide();
  m_staticText10->Hide();
  m_staticText11->Hide();
  m_sCertaintySeconds->Hide();
  m_androidTimeCertainty = new wxSpinCtrlDouble(m_sCertaintySeconds->GetParent(), wxID_ANY);
  m_androidTimeCertainty->SetDigits(15);
  m_androidTimeCertainty->SetRange(0, 172800);
  m_androidTimeCertainty->SetIncrement(.001);
  m_androidTimeCertainty->SetValue(m_Sight.m_TimeCertainty);
  auto* uncertaintySizer = m_sCertaintySeconds->GetContainingSizer();
  uncertaintySizer->Detach(m_staticText13);
  uncertaintySizer->Insert(0, m_staticText13, 0, wxEXPAND | wxALL, 8);
  uncertaintySizer->Insert(1, m_androidTimeCertainty, 0, wxEXPAND | wxALL, 8);
  m_androidTimeCertainty->Bind(wxEVT_SPINCTRLDOUBLE, [this](wxSpinDoubleEvent&) { MarkDirty(); Recompute(); });
  m_staticText13->SetLabel(m_Sight.m_Type == Sight::LUNAR ? _("Total UTC search span (seconds)") : _("Time uncertainty (seconds)"));
  m_androidSeconds = new wxSpinCtrlDouble(m_sSeconds->GetParent(), wxID_ANY);
  m_androidSeconds->SetDigits(3);
  m_androidSeconds->SetRange(0, 59.999);
  m_androidSeconds->SetIncrement(.001);
  m_androidSeconds->SetValue(UtcDateTime::Fields(m_Sight.m_DateTime).sec +
                           m_Sight.m_DateTime.GetMillisecond() / 1000.0);
  secondsSizer->Add(new wxStaticText(m_sSeconds->GetParent(), wxID_ANY,
                                     _("Hours (UTC, 0-23)")),
                    0, wxEXPAND | wxALL, 8);
  secondsSizer->Add(m_sHours, 0, wxEXPAND | wxALL, 8);
  secondsSizer->Add(new wxStaticText(m_sSeconds->GetParent(), wxID_ANY,
                                     _("Minutes (0-59)")),
                    0, wxEXPAND | wxALL, 8);
  secondsSizer->Add(m_sMinutes, 0, wxEXPAND | wxALL, 8);
  secondsSizer->Add(new wxStaticText(m_sSeconds->GetParent(), wxID_ANY,
                                     _("Seconds (fractional, UTC)")),
                    0, wxEXPAND | wxALL, 8);
  secondsSizer->Add(m_androidSeconds, 0, wxEXPAND | wxALL, 8);
  m_androidSeconds->Bind(wxEVT_SPINCTRLDOUBLE, [this](wxSpinDoubleEvent&) {
    MarkDirty(); Recompute();
  });
  auto* calculateLunar = new wxButton(m_panel81, wxID_ANY, _("Calculate lunar UTC"));
  m_panel81->GetSizer()->Insert(0, calculateLunar, 0, wxEXPAND | wxALL, 8);
  m_androidCalculateLunar = calculateLunar;
  calculateLunar->Show(m_Sight.m_Type == Sight::LUNAR);
  calculateLunar->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
    CalculateAndroidLunar();
  });
  m_sdbSizer1OK->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
    celestial_android::CommitNumbers(this);
    wxString error;
    if (!AndroidInputsValid(&error)) {
      CelestialMessageBox(error,
          _("Invalid observation"), wxOK | wxICON_WARNING, this);
      m_tCalculations->SetValue(error);
      return;
    }
    Recompute();
    m_androidAccepted = true;
    EndModal(wxID_OK);
  });
  CN_StyleAndroidControls(m_panel2);
  CN_StyleAndroidControls(m_panel81);
  m_tCalculations->SetMinSize(wxSize(0, 0));
  celestial_android::LayoutScrolls(this);
#endif
  Bind(wxEVT_CLOSE_WINDOW, &SightDialog::OnWindowClose, this);

  m_breadytorecompute = true;
  UpdateSight();
  m_transaction.StartTracking();
}

#ifdef __OCPN__ANDROID__
void SightDialog::OnEvtPanGesture(wxQT_PanGestureEvent& event) {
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

SightDialog::~SightDialog() {
  dialog_geometry::Save(this, _T("Sight"));
}

void SightDialog::MarkDirty() {
  m_transaction.MarkChanged();
}

void SightDialog::OnWindowClose(wxCloseEvent& event) {
  if (m_transaction.HasUnsavedChanges() && event.CanVeto()) {
    CelestialMessageDialog confirm(
        this, _("Discard your changes?"), _("Unsaved Sight"),
        wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);
    confirm.SetYesNoLabels(_("Discard Changes"), _("Keep Editing"));
    if (confirm.ShowModal() != wxID_YES) {
      event.Veto();
      return;
    }
  }
  if (IsModal())
    EndModal(wxID_CANCEL);
  else
    event.Skip();
}

#if 0
void SightDialog::SetColorScheme(ColorScheme cs)
{
      SetBackgroundColour(GetGlobalColor(_T("DILG1")));

      wxColour back_color = GetGlobalColor(_T("DILG2"));
      wxColour text_color = GetGlobalColor(_T("DILG3"));

      m_CancelButton->SetBackgroundColour(back_color);
      m_CancelButton->SetForegroundColour(text_color);

      m_OKButton->SetBackgroundColour(back_color);
      m_OKButton->SetForegroundColour(text_color);
}
#endif

void SightDialog::ApplyFindPosition(const Sight& candidate) {
  if (m_Sight.m_DRLat == candidate.m_DRLat &&
      m_Sight.m_DRLon == candidate.m_DRLon &&
      m_Sight.m_DRBoatPosition == candidate.m_DRBoatPosition &&
      m_Sight.m_DRMagneticAzimuth == candidate.m_DRMagneticAzimuth) return;
  m_Sight.m_DRLat = candidate.m_DRLat;
  m_Sight.m_DRLon = candidate.m_DRLon;
  m_Sight.m_DRBoatPosition = candidate.m_DRBoatPosition;
  m_Sight.m_DRMagneticAzimuth = candidate.m_DRMagneticAzimuth;
  MarkDirty();
  UpdateSight();
}

void SightDialog::OnFindBody(wxCommandEvent& event) {
#ifdef __OCPN__ANDROID__
  celestial_android::CommitNumbers(this);
  wxString inputError;
  if (!AndroidInputsValid(&inputError)) {
    CelestialMessageBox(inputError, _("Invalid observation"), wxOK | wxICON_WARNING, this);
    return;
  }
  Recompute();
#endif

  if (m_Sight.m_Type == Sight::LUNAR) {
#ifdef __OCPN__ANDROID__
    // POBsoft (1985-2026): Results must prepare the deferred Android search.
    // Cancellation returns to this editor without an empty results surface.
    if (!CalculateAndroidLunar()) return;
    LunarResultsDialog lunarresults_dialog(this, m_Sight);
#else
    Recompute();
    // Browsing alternate candidates changes the results dialog's report.
    // Keep the editor's solution and default candidate intact for saving.
    Sight preview = m_Sight;
    LunarResultsDialog lunarresults_dialog(this, preview);
#endif
    lunarresults_dialog.ShowModal();
  } else {
    Sight candidate = m_Sight;
    FindBodyDialog::CopyHsHandler copyHs;
    // A bearing sight has no Hs input: never put an altitude in its bearing.
    if (m_Sight.m_Type == Sight::ALTITUDE)
      copyHs = [this](const wxString& hs) {
        MarkDirty();
        m_tMeasurement->SetValue(hs);
      };
    FindBodyDialog findbody_dialog(this, candidate, copyHs);
    findbody_dialog.ShowModal();
    if (findbody_dialog.GetReturnCode() == wxID_OK) {
      ApplyFindPosition(candidate);
    }
  }
}

void SightDialog::OnFindLunarMoon(wxCommandEvent& event) {
#ifdef __OCPN__ANDROID__
  celestial_android::CommitNumbers(this);
  wxString inputError;
  if (!AndroidInputsValid(&inputError)) {
    CelestialMessageBox(inputError, _("Invalid observation"), wxOK | wxICON_WARNING, this);
    return;
  }
  Recompute();
#endif

  Sight lunarSight = m_Sight;
  if (m_Sight.m_LunarSeparateTimes)
    lunarSight.m_DateTime +=
        wxTimeSpan::Milliseconds(static_cast<long long>(std::llround(1000.0 * m_Sight.m_LunarMoonTimeOffsetSeconds)));
  lunarSight.m_Body = _T("Moon");
  lunarSight.m_Type = Sight::ALTITUDE;
  lunarSight.m_BodyLimb = m_Sight.m_LunarMoonLimb;
  lunarSight.m_Measurement = m_Sight.m_LunarMoonAltitude;
  lunarSight.Recompute(m_clock_offset);
  FindBodyDialog findbody_dialog(this, lunarSight, [this](const wxString& hs) {
    MarkDirty();
    m_tLunarMoonAltitude->SetValue(hs);
  });
  findbody_dialog.ShowModal();
  if (findbody_dialog.GetReturnCode() == wxID_OK) {
    ApplyFindPosition(lunarSight);
  }
}

void SightDialog::OnFindLunarBody(wxCommandEvent& event) {
#ifdef __OCPN__ANDROID__
  celestial_android::CommitNumbers(this);
  wxString inputError;
  if (!AndroidInputsValid(&inputError)) {
    CelestialMessageBox(inputError, _("Invalid observation"), wxOK | wxICON_WARNING, this);
    return;
  }
  Recompute();
#endif

  Sight lunarSight = m_Sight;
  if (m_Sight.m_LunarSeparateTimes)
    lunarSight.m_DateTime +=
        wxTimeSpan::Milliseconds(static_cast<long long>(std::llround(1000.0 * m_Sight.m_LunarBodyTimeOffsetSeconds)));
  lunarSight.m_Type = Sight::ALTITUDE;
  lunarSight.m_BodyLimb = m_Sight.m_LunarBodyLimb;
  lunarSight.m_Measurement = m_Sight.m_LunarBodyAltitude;
  lunarSight.Recompute(m_clock_offset);
  FindBodyDialog findbody_dialog(this, lunarSight, [this](const wxString& hs) {
    MarkDirty();
    m_tLunarBodyAltitude->SetValue(hs);
  });
  findbody_dialog.ShowModal();
  if (findbody_dialog.GetReturnCode() == wxID_OK) {
    ApplyFindPosition(lunarSight);
  }
}

wxDateTime SightDialog::DateTime() {
  wxDateTime datetime = m_Calendar->GetDate();

  double hours, minutes, seconds;
  hours = m_sHours->GetValue();
  minutes = m_sMinutes->GetValue();
  seconds = m_sSeconds->GetValue();
#ifdef __OCPN__ANDROID__
  if (m_androidSeconds) seconds = m_androidSeconds->GetValue();
#endif

#ifdef __OCPN__ANDROID__
  return UtcDateTime::FromCalendar(datetime, hours, minutes, seconds);
#else
  double i;
  datetime.SetHour(hours);
  datetime.SetMinute(minutes);
  datetime.SetSecond(seconds);
  datetime.SetMillisecond(1000 * modf(seconds, &i));

  return datetime;
#endif
}

#ifdef __OCPN__ANDROID__
double SightDialog::RelativeWatchSeconds(NauticalTimeCtrl* control) const {
  if (!control) return 0;
  const auto f = UtcDateTime::Fields(control->GetValue());
  const double reference = m_sHours->GetValue() * 3600 + m_sMinutes->GetValue() * 60 +
    (m_androidSeconds ? m_androidSeconds->GetValue() : m_sSeconds->GetValue());
  double difference = f.hour * 3600 + f.min * 60 + f.sec + f.msec / 1000.0 - reference;
  if (difference > 43200) difference -= 86400;
  if (difference < -43200) difference += 86400;
  return difference;
}
#else
int SightDialog::RelativeWatchSeconds(NauticalTimeCtrl* control) const {
  if (!control) return 0;
  const int reference = m_sHours->GetValue() * 3600 +
                        m_sMinutes->GetValue() * 60 +
                        m_sSeconds->GetValue();
  const wxDateTime value = control->GetValue();
  int difference = value.GetHour() * 3600 + value.GetMinute() * 60 +
                   value.GetSecond() - reference;
  if (difference > 43200) difference -= 86400;
  if (difference < -43200) difference += 86400;
  return difference;
}
#endif

void SightDialog::UpdateLunarTimeControls() {
  if (!m_lunarTimingBox || !m_lunarSeparateTimes) return;
  const bool lunar = m_cType->GetSelection() == LUNAR;
  const bool separate = lunar && m_lunarSeparateTimes->GetValue();
  const bool moving = separate && m_lunarMovingObserver->GetValue();
  m_lunarTimingBox->Show(lunar);
  m_lunarMoonTime->Enable(separate);
  m_lunarBodyTime->Enable(separate);
  m_lunarMovingObserver->Enable(separate);
  m_lunarCourseTrue->Enable(moving);
  m_lunarSpeedKnots->Enable(moving);
  m_panel2->Layout();
  m_panel2->FitInside();
}

void SightDialog::OnSetDefaults(wxCommandEvent& event) {
#ifdef __OCPN__ANDROID__
  wxString error;
  if (!AndroidInputsValid(&error)) {
    CelestialMessageBox(error, _("Invalid observation"), wxOK | wxICON_WARNING, this);
    return;
  }
#endif
  wxFileConfig* pConf = GetOCPNConfigObject();
  pConf->SetPath(_T("/PlugIns/CelestialNavigation"));

  double value;
  m_tEyeHeight->GetValue().ToDouble(&value);
  pConf->Write(_T("DefaultEyeHeight"), value);
  m_tTemperature->GetValue().ToDouble(&value);
  pConf->Write(_T("DefaultTemperature"), value);
  m_tPressure->GetValue().ToDouble(&value);
  pConf->Write(_T("DefaultPressure"), value);
  m_tIndexError->GetValue().ToDouble(&value);
  pConf->Write(_T("DefaultIndexError"), value);
  pConf->Write(_T("DefaultDIPShort"), m_cbDipShort->GetValue());
  m_tDipShortDistance->GetValue().ToDouble(&value);
  pConf->Write(_T("DefaultDIPShortDistance"), value);
  pConf->Write(_T("DefaultArtificialHorizon"),
               m_cbArtificialHorizon->GetValue());
  pConf->Write(_T("DefaultBubbleHorizon"),
               m_cType->GetSelection() == ALTITUDE && m_cbBubbleHorizon->GetValue());
#ifdef __OCPN__ANDROID__
  // POBsoft (1985-2026): persist this explicit action before Android can stop.
  pConf->Flush();
#endif
}

void SightDialog::RecomputeDMM() {
#ifndef __OCPN__ANDROID__
  if (!m_breadytorecompute) return;
  // SetValue sends a text event even for unchanged text. Format all three
  // angles silently, then read the final displayed values together.
  for (auto* field : {m_tMeasurement, m_tLunarMoonAltitude, m_tLunarBodyAltitude})
    field->ChangeValue(toSDMM_PlugIn(0, ReadSightAngle(field->GetValue()), true));
  UpdateSight(m_notebook1->GetCurrentPage() == m_panel81);
#else
  // POBsoft (1985-2026): native page events during decoration precede the
  // exact decimal fields. Never parse the temporary desktop-rounded text.
  if (!m_breadytorecompute) return;
  celestial_android::CommitNumbers(this);
  wxString inputError;
  if (!AndroidInputsValid(&inputError)) {
    CelestialMessageBox(inputError, _("Invalid observation"), wxOK | wxICON_WARNING, this);
    return;
  }
  Recompute();
  m_Sight.m_Measurement = ReadSightAngle(m_tMeasurement->GetValue());
  m_tMeasurement->ChangeValue(celestial_android::NumberText(m_Sight.m_Measurement));
  m_Sight.m_LunarMoonAltitude = ReadSightAngle(m_tLunarMoonAltitude->GetValue());
  m_tLunarMoonAltitude->ChangeValue(celestial_android::NumberText(m_Sight.m_LunarMoonAltitude));
  m_Sight.m_LunarBodyAltitude = ReadSightAngle(m_tLunarBodyAltitude->GetValue());
  m_tLunarBodyAltitude->ChangeValue(celestial_android::NumberText(m_Sight.m_LunarBodyAltitude));
#endif
}

#ifdef __OCPN__ANDROID__
bool SightDialog::CalculateAndroidLunar() {
  // POBsoft (1985-2026): one owned cancellable calculation for both actions.
  QGuiApplication::inputMethod()->commit();
  celestial_android::CommitNumbers(this);
  if (auto* focus = QApplication::focusWidget()) focus->clearFocus();
  QGuiApplication::inputMethod()->reset();
  QGuiApplication::inputMethod()->hide();
  wxString inputError;
  if (!AndroidInputsValid(&inputError)) {
    CelestialMessageBox(inputError, _("Invalid observation"), wxOK | wxICON_WARNING, this);
    return false;
  }
  Recompute();
  if (m_Sight.m_Type != Sight::LUNAR) {
    CelestialMessageBox(_("Select Lunar distance as the sight type first."), _("Lunar calculation"), wxOK | wxICON_INFORMATION, this);
    return false;
  }
  if (!m_Sight.m_androidLunarInputs.empty()) return true;
  Sight candidate = m_Sight;
  wxString error;
  const bool completed = celestial_android::RunJob(this, _("Search lunar UTC"),
      [&](celestial_android::JobState& state) {
        state.Progress("Searching the total UTC span around the entered time...");
        candidate.m_androidLunarSearch = true;
        candidate.m_androidCheckpoint = [&state]() { state.Checkpoint(); };
        candidate.Recompute(m_clock_offset);
      }, &error);
  candidate.m_androidCheckpoint = {};
  candidate.m_androidLunarSearch = false;
  if (completed) {
    m_Sight = candidate;
    m_tCalculations->SetValue(m_Sight.m_CalcStr);
  } else if (!error.empty()) {
    CelestialMessageBox(error, _("Lunar calculation"), wxOK | wxICON_ERROR, this);
  }
  return completed;
}

bool SightDialog::AndroidInputsValid(wxString* error) const {
  // POBsoft (1985-2026): reject invalid stored/Find positions before Save.
  if (!std::isfinite(m_Sight.m_DRLat) || !std::isfinite(m_Sight.m_DRLon) ||
      m_Sight.m_DRLat < -90 || m_Sight.m_DRLat > 90 ||
      m_Sight.m_DRLon < -180 || m_Sight.m_DRLon > 180) {
    if (error) *error = _("Check the DR position using Find. Latitude must be "
                          "between -90 and 90 degrees and longitude between "
                          "-180 and 180 degrees.");
    return false;
  }
  const double unlimited = std::numeric_limits<double>::max();
  auto number = [&](wxTextCtrl* field, const wxString& name, double minimum,
                    double maximum = std::numeric_limits<double>::max()) {
    double value = 0;
    if (field->GetValue().ToDouble(&value) && std::isfinite(value) &&
        value >= minimum && value <= maximum) return true;
    if (error) *error = _("Check ") + name + _(". Enter a finite number in the stated units and allowed range.");
    return false;
  };
  auto angle = [&](wxTextCtrl* field, const wxString& name, double maximum) {
    double value = 0;
    if (ParseNavigationAngle(field->GetValue(), NavigationAngleKind::Generic,
                             0.0, maximum, &value)) return true;
    if (error) *error = _("Check ") + name + _(". Enter degrees or degrees and decimal minutes within the allowed range.");
    return false;
  };
  if (!angle(m_tMeasurement, _("measured angle"), m_cType->GetSelection() == AZIMUTH ? 360.0 : 180.0) ||
      !number(m_tMeasurementCertainty, _("measurement uncertainty (arcminutes)"), 0) ||
      !number(m_tEyeHeight, _("eye height (m)"), 0) ||
      !number(m_tTemperature, _("temperature (C; above absolute zero)"), std::nextafter(-273.15, unlimited)) ||
      !number(m_tPressure, _("pressure (hPa; positive)"), std::numeric_limits<double>::min()) ||
      !number(m_tIndexError, _("index error (arcminutes)"), -unlimited) ||
      !number(m_tDipShortDistance, _("short-horizon distance (NM)"), m_cbDipShort->GetValue() ? std::numeric_limits<double>::min() : 0) ||
      !number(m_tShiftNm, _("DR shift distance (NM)"), 0) ||
      !number(m_tShiftBearing, _("DR shift bearing (degrees)"), 0, 360)) return false;
  if (m_cType->GetSelection() == LUNAR &&
      (!angle(m_tLunarMoonAltitude, _("Moon altitude"), 180) ||
       !angle(m_tLunarBodyAltitude, _("body altitude"), 180) ||
       !number(m_lunarMoonAltitudeUncertainty, _("Moon altitude uncertainty (arcminutes)"), 0) ||
       !number(m_lunarBodyAltitudeUncertainty, _("body altitude uncertainty (arcminutes)"), 0) ||
       !number(m_lunarCourseTrue, _("course (degrees true)"), 0, 360) ||
       !number(m_lunarSpeedKnots, _("speed (knots)"), 0))) return false;
  return true;
}
#endif

void SightDialog::UpdateSight(bool requireLunarResult) {
  const auto selectedType =
      static_cast<Sight::Type>(m_cType->GetSelection());
  const bool leavingLunar =
      m_breadytorecompute && m_Sight.m_Type == Sight::LUNAR &&
      selectedType != Sight::LUNAR;
  Sight::BodyLimb displayedLimb =
      static_cast<Sight::BodyLimb>(m_cLimb->GetSelection());

  // Lunar and ordinary sights historically shared this control and storage
  // field even though it has two different meanings. Never reinterpret a
  // lunar UTC search span (often 24 hours) as an altitude/azimuth time
  // uncertainty. When producing an altitude copy, use the body's recorded Hs
  // and altitude limb rather than the lunar-distance angle/contact.
  if (leavingLunar) {
    m_sCertaintySeconds->SetValue(0);
#ifdef __OCPN__ANDROID__
    if (m_androidTimeCertainty) m_androidTimeCertainty->SetValue(0);
#endif
    if (selectedType == Sight::ALTITUDE) {
#ifdef __OCPN__ANDROID__
      m_tMeasurement->ChangeValue(celestial_android::NumberText(m_Sight.m_LunarBodyAltitude));
#else
      m_tMeasurement->ChangeValue(
          toSDMM_PlugIn(0, m_Sight.m_LunarBodyAltitude, true));
#endif
      displayedLimb = m_Sight.m_LunarBodyLimb;
      if (m_Sight.m_LunarSeparateTimes) {
        const wxDateTime bodyTime = UtcDateTime::AddSeconds(
            m_Sight.m_DateTime, m_Sight.m_LunarBodyTimeOffsetSeconds);
        m_Calendar->SetDate(UtcDateTime::CalendarDate(bodyTime));
        m_sHours->SetValue(UtcDateTime::Fields(bodyTime).hour);
        m_sMinutes->SetValue(UtcDateTime::Fields(bodyTime).min);
        m_sSeconds->SetValue(UtcDateTime::Fields(bodyTime).sec);
#ifdef __OCPN__ANDROID__
        if (m_androidSeconds) m_androidSeconds->SetValue(UtcDateTime::Fields(bodyTime).sec + bodyTime.GetMillisecond() / 1000.0);
#endif
      }
    } else {
      displayedLimb = Sight::CENTER;
    }
  }

  m_cbMagneticAzimuth->Enable(selectedType == Sight::AZIMUTH);
  m_cLimb->Enable(selectedType != Sight::AZIMUTH);
  m_cbBubbleHorizon->Enable(selectedType == Sight::ALTITUDE);
  if (selectedType != Sight::ALTITUDE) m_cbBubbleHorizon->SetValue(false);
  const bool noDip = m_cbArtificialHorizon->GetValue() ||
                     m_cbBubbleHorizon->GetValue();
  m_tEyeHeight->Enable(!noDip);
  m_tDipShortDistance->Enable(!noDip && m_cbDipShort->GetValue());

  m_fgSizerLunar->Show(selectedType == Sight::LUNAR);
#ifdef __OCPN__ANDROID__
  if (m_androidCalculateLunar) m_androidCalculateLunar->Show(selectedType == Sight::LUNAR);
#endif
  if (selectedType == Sight::LUNAR) {
#ifdef __OCPN__ANDROID__
    m_bFindBody->SetLabel(_("Results"));
#else
    m_bFindBody->SetLabel(_T("Time"));
#endif
    m_sbSizerSight->GetStaticBox()->SetLabel(_T("Lunar distance (LDOpc)"));
    m_cLimb->Clear();
    m_cLimb->Append(_T("Near"));
    m_cLimb->Append(_T("Far"));
    m_cLimb->SetSelection(static_cast<int>(displayedLimb));
    m_staticText13->SetLabel(_("Total UTC search span (seconds)"));
  } else if (selectedType == Sight::AZIMUTH) {
    m_bFindBody->SetLabel(_T("Find"));
    m_sbSizerSight->GetStaticBox()->SetLabel(
        _T("Celestial body bearing (not a terrestrial horizontal angle)"));
    m_cLimb->Clear();
    m_cLimb->Append(_T("Center"));
    m_cLimb->SetSelection(0);
    m_staticText13->SetLabel(_("Seconds"));
  } else {
    m_bFindBody->SetLabel(_T("Find"));
    m_sbSizerSight->GetStaticBox()->SetLabel(_T("Sight measurement (Hs)"));
    m_cLimb->Clear();
    m_cLimb->Append(_T("Lower"));
    m_cLimb->Append(_T("Center"));
    m_cLimb->Append(_T("Upper"));
    m_cLimb->SetSelection(static_cast<int>(displayedLimb));
    m_staticText13->SetLabel(_("Seconds"));
  }
  // Text/choice events can be emitted while the derived dialog constructor
  // is still populating the generated controls.  The lunar-only controls are
  // created later in that constructor, so do not dereference them during an
  // early Recompute event.
  if (m_lunarBodyDistanceContact) {
    m_lunarBodyDistanceContact->Enable(
        m_cType->GetSelection() == LUNAR &&
        !m_cBody->GetStringSelection().Cmp(_T("Sun")));
  }
  UpdateLunarTimeControls();
  m_fgPanelSizer->Layout();

  if (!m_breadytorecompute) return;
#ifdef __OCPN__ANDROID__
  wxString inputError;
  if (!AndroidInputsValid(&inputError)) {
    m_tCalculations->SetValue(inputError);
    return;
  }
#endif

  m_Sight.m_Type = selectedType;
  m_Sight.m_Body = m_cBody->GetStringSelection();
  m_Sight.m_BodyLimb = (Sight::BodyLimb)m_cLimb->GetSelection();

  if (!m_Sight.m_Body.Cmp(_T("Moon")) && m_cType->GetSelection() == LUNAR) {
    CelestialMessageDialog w(
        m_parent,
        _("Lunar shot will be invalid taking distance from moon to itself"),
        _("Warning"), wxOK | wxICON_WARNING);
    w.ShowModal();
  }

  m_Sight.m_DateTime = DateTime();
#ifdef __OCPN__ANDROID__
  m_Sight.m_TimeCertainty = m_androidTimeCertainty ? m_androidTimeCertainty->GetValue() : m_Sight.m_TimeCertainty;
  m_staticText13->SetLabel(m_Sight.m_Type == Sight::LUNAR ? _("Total UTC search span (seconds)") : _("Time uncertainty (seconds)"));
#else
  m_Sight.m_TimeCertainty = m_sCertaintySeconds->GetValue();
#endif
  if (m_Sight.m_Type == Sight::LUNAR && m_Sight.m_TimeCertainty == 0) {
    m_Sight.m_TimeCertainty = 86400;
    m_sCertaintySeconds->SetValue(m_Sight.m_TimeCertainty);
#ifdef __OCPN__ANDROID__
    if (m_androidTimeCertainty) m_androidTimeCertainty->SetValue(m_Sight.m_TimeCertainty);
#endif
  }

  m_Sight.m_Measurement = ReadSightAngle(m_tMeasurement->GetValue());

  m_tMeasurementCertainty->GetValue().ToDouble(&m_Sight.m_MeasurementCertainty);

  m_Sight.m_LunarMoonAltitude =
      ReadSightAngle(m_tLunarMoonAltitude->GetValue());
  m_Sight.m_LunarMoonLimb = (Sight::BodyLimb)m_cLunarMoonLimb->GetSelection();
  m_Sight.m_LunarBodyAltitude =
      ReadSightAngle(m_tLunarBodyAltitude->GetValue());
  m_Sight.m_LunarBodyLimb = (Sight::BodyLimb)m_cLunarBodyLimb->GetSelection();
  m_Sight.m_LunarBodyDistanceLimb =
      (Sight::BodyLimb)m_lunarBodyDistanceContact->GetSelection();
  m_lunarMoonAltitudeUncertainty->GetValue().ToDouble(
      &m_Sight.m_LunarMoonAltitudeUncertainty);
  m_lunarBodyAltitudeUncertainty->GetValue().ToDouble(
      &m_Sight.m_LunarBodyAltitudeUncertainty);
  m_Sight.m_LunarSeparateTimes = m_lunarSeparateTimes->GetValue();
  m_Sight.m_LunarTimeIsWatch = m_lunarTimeBasis->GetSelection() == 1;
  m_Sight.m_LunarMoonTimeOffsetSeconds =
      m_Sight.m_LunarSeparateTimes ? RelativeWatchSeconds(m_lunarMoonTime) : 0;
  m_Sight.m_LunarBodyTimeOffsetSeconds =
      m_Sight.m_LunarSeparateTimes ? RelativeWatchSeconds(m_lunarBodyTime) : 0;
  m_Sight.m_LunarMovingObserver =
      m_Sight.m_LunarSeparateTimes && m_lunarMovingObserver->GetValue();
  m_lunarCourseTrue->GetValue().ToDouble(&m_Sight.m_LunarCourseTrue);
  m_lunarSpeedKnots->GetValue().ToDouble(&m_Sight.m_LunarSpeedKnots);

  m_tEyeHeight->GetValue().ToDouble(&m_Sight.m_EyeHeight);
  m_tTemperature->GetValue().ToDouble(&m_Sight.m_Temperature);
  m_tPressure->GetValue().ToDouble(&m_Sight.m_Pressure);
  m_tIndexError->GetValue().ToDouble(&m_Sight.m_IndexError);
  m_Sight.m_DipShort = m_cbDipShort->GetValue();
  m_tDipShortDistance->GetValue().ToDouble(&m_Sight.m_DipShortDistance);
  m_Sight.m_ArtificialHorizon = m_cbArtificialHorizon->GetValue();
  m_Sight.m_BubbleHorizon = m_cbBubbleHorizon->GetValue();
  m_Sight.m_Remarks = m_remarks->GetValue();

  wxColour fc = m_ColourPicker->GetColour();
  // Do not replace an existing user's descriptive name just because the
  // editor recomputes the sight. Only a real colour change gets a new label.
  if (fc.Red() != m_Sight.m_Colour.Red() ||
      fc.Green() != m_Sight.m_Colour.Green() ||
      fc.Blue() != m_Sight.m_Colour.Blue())
    m_Sight.m_ColourName = SightColourLabel(fc);
  UpdateColourChoice();

  m_Sight.m_Colour =
      wxColour(fc.Red(), fc.Green(), fc.Blue(), m_sTransparency->GetValue());

  m_Sight.m_bMagneticNorth = m_cbMagneticAzimuth->GetValue();

  m_tShiftNm->GetValue().ToDouble(&m_Sight.m_ShiftNm);
  m_tShiftBearing->GetValue().ToDouble(&m_Sight.m_ShiftBearing);
  m_Sight.m_bMagneticShiftBearing = m_cbMagneticShiftBearing->GetValue();

#ifdef __OCPN__ANDROID__
  m_Sight.Recompute(m_clock_offset);
  // Focus/spin events with unchanged inputs must not reset report scrolling.
  if (m_tCalculations->GetValue() != m_Sight.m_CalcStr)
    m_tCalculations->SetValue(m_Sight.m_CalcStr);
#else
  if (selectedType == Sight::LUNAR) {
    // Keep edits cheap. The first request for Calculations, Time or Save
    // runs the same full solver as before, including no-solution reports.
    // Avoid checking local ephemeris files on every keystroke when
    // there is no previous solution to reuse.
    const bool canReuse = m_Sight.m_LunarCalculation && !m_solvedLunarInputs.empty();
    const auto inputs = requireLunarResult || canReuse
                            ? m_Sight.LunarInputKey(m_clock_offset)
                            : std::string();
    if (!canReuse || inputs != m_solvedLunarInputs) {
      if (requireLunarResult) {
        wxBusyCursor busy;
        m_Sight.Recompute(m_clock_offset);
        m_solvedLunarInputs = inputs;
      } else {
        m_solvedLunarInputs.clear();
        m_Sight.InvalidateLunarResult(m_clock_offset);
      }
      m_tCalculations->ChangeValue(m_Sight.m_CalcStr);
    }
  } else {
    m_solvedLunarInputs.clear();
    m_Sight.Recompute(m_clock_offset);
    m_tCalculations->SetValue(m_Sight.m_CalcStr);
  }
#endif

  Refresh();
}

void SightDialog::UpdateColourChoice() {
  if (!m_colourPalette) return;
  const auto colour = m_ColourPicker->GetColour();
  const int index = SightPaletteIndex(colour);
  m_colourPalette->SetString(SightPalette().size(), index < 0
      ? SightColourLabel(colour) : _("Custom"));
  m_colourPalette->SetSelection(index < 0 ? SightPalette().size() : index);
}

double SightDialog::BodyAltitude(wxString body) {
  Sight lunar(Sight::ALTITUDE, body, Sight::CENTER, wxDateTime::Now(), 0, 0, 0);
  double lat1, lat2, lon1, lon2;
  celestial_navigation_pi_BoatPos(lat1, lon1);
  lunar.BodyLocation(lunar.m_DateTime, &lat2, &lon2, 0, 0, 0);
  double bearing, dist;
  ll_gc_ll_reverse(lat1, lon1, lat2, lon2, &bearing, &dist);
  return 90 - dist / 60;
}

void SightDialog::OnShowDefinitions(wxCommandEvent& event) {
  ShowBundledHtmlHelp(this, _("Celestial Navigation Definitions"),
                      _T("Celestial_Navigation_Definitions.html"));
}
