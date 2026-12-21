/******************************************************************************
 *
 * Project:  OpenCPN
 * Purpose:  Celestial Navigation Support
 * Author:   Sean D'Epagnier
 *
 ***************************************************************************
 *   Copyright (C) 2014 by Sean D'Epagnier                                 *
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

#ifndef _SIGHTDIALOG_H_
#define _SIGHTDIALOG_H_

#include <string>
#include "wx/listctrl.h"
#include "wx/calctrl.h"

#include "CelestialNavigationUI.h"
#include "DialogTransactionState.h"

#ifdef __OCPN__ANDROID__
#include <wx/qt/private/wxQtGesture.h>
#endif

class Sight;
class wxCheckBox;
class wxStaticBoxSizer;
class wxTimePickerCtrl;
class NauticalTimeCtrl;
class wxCloseEvent;

class SightDialog : public SightDialogBase {
public:
  enum { ALTITUDE, AZIMUTH, LUNAR };
  enum class Mode { Create, Edit };

  SightDialog(wxWindow* parent, Sight& sight, int clock_offset,
              const wxDateTime& markedUtc = wxDateTime(),
              Mode mode = Mode::Edit);
  ~SightDialog();

  //    void SetColorScheme(ColorScheme cs);

  void OnSetDefaults(wxCommandEvent& event);
  void Recompute(wxCommandEvent& event) {
    MarkDirty();
    UpdateSight();
  }
  void RecomputeCalendar(wxCalendarEvent& event) {
    MarkDirty();
    UpdateSight();
  }
  void RecomputeSpin(wxSpinEvent& event) {
    MarkDirty();
    UpdateSight();
  }
  void RecomputeScroll(wxScrollEvent& event) {
    MarkDirty();
    UpdateSight();
  }
  void RecomputeDMM(wxNotebookEvent& event) { RecomputeDMM(); }
  void RecomputeDMM(wxCommandEvent& event) {
    MarkDirty();
    RecomputeDMM();
  }

  void RecomputeColor(wxColourPickerEvent& event) {
    MarkDirty();
    UpdateSight();
  }
  void NewBody();
  void NewBody(wxCommandEvent& event) {
    MarkDirty();
    NewBody();
    UpdateSight();
  }
  void OnFindBody(wxCommandEvent& event);
  void OnFindLunarMoon(wxCommandEvent& event);
  void OnFindLunarBody(wxCommandEvent& event);
  void OnShowDefinitions(wxCommandEvent& event);

  wxDateTime DateTime();
  // All save paths call this after ShowModal. Re-read controls even if the
  // last typed value has not sent a change event.
  void Recompute() { UpdateSight(true); }
  void RecomputeDMM();
  bool Accepted() const {
#ifdef __OCPN__ANDROID__
    return m_androidAccepted;
#else
    return GetReturnCode() == wxID_OK;
#endif
  }
  void UpdateLunarTimeControls();
#ifdef __OCPN__ANDROID__
  double RelativeWatchSeconds(NauticalTimeCtrl* control) const;
#else
  int RelativeWatchSeconds(NauticalTimeCtrl* control) const;
#endif
  void SetClockOffset(int seconds) {
    m_clock_offset = seconds;
    Recompute();
  }

private:
#ifdef __OCPN__ANDROID__
  wxSpinCtrlDouble* m_androidSeconds = nullptr;
  wxSpinCtrlDouble* m_androidTimeCertainty = nullptr;
  bool m_androidAccepted = false;
  bool AndroidInputsValid(wxString* error) const;
  bool CalculateAndroidLunar();
  wxButton* m_androidCalculateLunar = nullptr;
#endif
  void UpdateSight(bool requireLunarResult = false);
#ifndef __OCPN__ANDROID__
  std::string m_solvedLunarInputs;
#endif
  void ApplyFindPosition(const Sight& candidate);
  void MarkDirty();
  void UpdateColourChoice();
  void OnWindowClose(wxCloseEvent& event);
  double BodyAltitude(wxString body);
#ifdef __OCPN__ANDROID__
  void OnEvtPanGesture(wxQT_PanGestureEvent& event);
#endif

  Sight& m_Sight;
  wxChoice* m_colourPalette = nullptr;
  int m_clock_offset;
  bool m_breadytorecompute;
  DialogTransactionState m_transaction;
  wxChoice* m_lunarBodyDistanceContact;
  wxTextCtrl* m_lunarMoonAltitudeUncertainty;
  wxTextCtrl* m_lunarBodyAltitudeUncertainty;
  wxStaticBoxSizer* m_lunarTimingBox;
  wxCheckBox* m_lunarSeparateTimes;
  NauticalTimeCtrl* m_lunarMoonTime;
  NauticalTimeCtrl* m_lunarBodyTime;
  wxChoice* m_lunarTimeBasis;
  wxCheckBox* m_lunarMovingObserver;
  wxTextCtrl* m_lunarCourseTrue;
  wxTextCtrl* m_lunarSpeedKnots;
  wxTextCtrl* m_remarks = nullptr;

  int m_lastPanX;
  int m_lastPanY;
};

#endif
// _SIGHTDIALOG_H_
