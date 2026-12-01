///////////////////////////////////////////////////////////////////////////
// C++ code generated with wxFormBuilder (version 4.2.1-0-g80c4cb6)
// http://www.wxformbuilder.org/
//
// PLEASE DO *NOT* EDIT THIS FILE!
///////////////////////////////////////////////////////////////////////////

#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/listctrl.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/string.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/tglbtn.h>
#include <wx/sizer.h>
#include <wx/dialog.h>
#include <wx/stattext.h>
#include <wx/choice.h>
#include <wx/checkbox.h>
#include <wx/textctrl.h>
#include <wx/statbox.h>
#include <wx/panel.h>
#include <wx/scrolwin.h>
#include <wx/calctrl.h>
#include <wx/spinctrl.h>
#include <wx/slider.h>
#include <wx/clrpicker.h>
#include <wx/notebook.h>
#include <wx/html/htmlwin.h>
#include <wx/combobox.h>

#include "wxWTranslateCatalog.h"

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class CelestialNavigationDialogBase
///////////////////////////////////////////////////////////////////////////////
class CelestialNavigationDialogBase : public wxDialog
{
	private:

	protected:
		wxListCtrl* m_lSights;
		wxButton* m_bNewSight;
		wxButton* m_bFix;
		wxButton* m_bDuplicateSight;
		wxButton* m_bClockOffset;
		wxButton* m_bEditSight;
		wxToggleButton* m_tbHide;
		wxButton* m_bDeleteSight;
		wxButton* m_bDocumentation;
		wxButton* m_bDeleteAllSights;

		// Virtual event handlers, override them in your derived class
		virtual void OnClose( wxCloseEvent& event ) { event.Skip(); }
		virtual void OnEditMouse( wxMouseEvent& event ) { event.Skip(); }
		virtual void OnSightListLeftDown( wxMouseEvent& event ) { event.Skip(); }
		virtual void OnColumnHeaderClick( wxListEvent& event ) { event.Skip(); }
		virtual void OnEdit( wxListEvent& event ) { event.Skip(); }
		virtual void OnSightSelected( wxListEvent& event ) { event.Skip(); }
		virtual void OnNew( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnFix( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnDuplicate( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnClockOffset( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnEdit( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnHide( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnDelete( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnDocumentation( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnDeleteAll( wxCommandEvent& event ) { event.Skip(); }


	public:

		CelestialNavigationDialogBase( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = _("Celestial Navigation Sights"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize( 500,294 ), long style = wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER );

		~CelestialNavigationDialogBase();

};

///////////////////////////////////////////////////////////////////////////////
/// Class SightDialogBase
///////////////////////////////////////////////////////////////////////////////
class SightDialogBase : public wxDialog
{
	private:

	protected:
		wxNotebook* m_notebook1;
		wxScrolledWindow* m_panel1;
		wxFlexGridSizer* m_fgPanelSizer;
		wxStaticText* m_staticText1;
		wxChoice* m_cType;
		wxCheckBox* m_cbMagneticAzimuth;
		wxStaticText* m_staticText2;
		wxChoice* m_cBody;
		wxButton* m_bFindBody;
		wxStaticText* m_staticText3;
		wxChoice* m_cLimb;
		wxStaticBoxSizer* m_sbSizerSight;
		wxStaticText* m_staticText6;
		wxTextCtrl* m_tMeasurement;
		wxStaticText* m_staticText8;
		wxTextCtrl* m_tMeasurementCertainty;
		wxBoxSizer* m_fgSizerLunar;
		wxStaticText* m_staticText12;
		wxTextCtrl* m_tLunarMoonAltitude;
		wxButton* m_bFindLunarMoon;
		wxStaticText* m_staticText121;
		wxChoice* m_cLunarMoonLimb;
		wxStaticText* m_staticText122;
		wxTextCtrl* m_tLunarBodyAltitude;
		wxButton* m_bFindLunarBody;
		wxStaticText* m_staticText1211;
		wxChoice* m_cLunarBodyLimb;
		wxScrolledWindow* m_panel2;
		wxCalendarCtrl* m_Calendar;
		wxSpinCtrl* m_sHours;
		wxStaticText* m_staticText9;
		wxSpinCtrl* m_sMinutes;
		wxStaticText* m_staticText10;
		wxSpinCtrl* m_sSeconds;
		wxStaticText* m_staticText11;
		wxSpinCtrl* m_sCertaintySeconds;
		wxStaticText* m_staticText13;
		wxPanel* m_panel6;
		wxStaticText* m_staticText211;
		wxTextCtrl* m_tShiftNm;
		wxStaticText* m_staticText23;
		wxStaticText* m_staticText24;
		wxTextCtrl* m_tShiftBearing;
		wxStaticText* m_staticText25;
		wxCheckBox* m_cbMagneticShiftBearing;
		wxPanel* m_panel3;
		wxStaticText* m_staticText14;
		wxSlider* m_sTransparency;
		wxStaticText* m_staticText18;
		wxColourPickerCtrl* m_ColourPicker;
		wxPanel* m_panel8;
		wxStaticText* m_staticText15;
		wxTextCtrl* m_tEyeHeight;
		wxStaticText* m_staticText16;
		wxStaticText* m_staticText17;
		wxTextCtrl* m_tTemperature;
		wxStaticText* m_staticText19;
		wxStaticText* m_staticText20;
		wxTextCtrl* m_tPressure;
		wxStaticText* m_staticText21;
		wxStaticText* m_staticText30;
		wxTextCtrl* m_tIndexError;
		wxStaticText* m_staticText31;
		wxCheckBox* m_cbDipShort;
		wxTextCtrl* m_tDipShortDistance;
		wxStaticText* m_staticText40;
		wxCheckBox* m_cbArtificialHorizon;
                wxStaticText* m_staticText41;
                wxChoice* m_cArtificialHorizonType;
		wxButton* m_bSetDefaults;
		wxPanel* m_panel81;
		wxTextCtrl* m_tCalculations;
		wxButton* m_bShowDefinitions;
		wxStdDialogButtonSizer* m_sdbSizer1;
		wxButton* m_sdbSizer1OK;
		wxButton* m_sdbSizer1Cancel;

		// Virtual event handlers, override them in your derived class
		virtual void RecomputeDMM( wxNotebookEvent& event ) { event.Skip(); }
		virtual void Recompute( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnFindBody( wxCommandEvent& event ) { event.Skip(); }
		virtual void RecomputeDMM( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnFindLunarMoon( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnFindLunarBody( wxCommandEvent& event ) { event.Skip(); }
		virtual void RecomputeCalendar( wxCalendarEvent& event ) { event.Skip(); }
		virtual void RecomputeSpin( wxSpinEvent& event ) { event.Skip(); }
		virtual void RecomputeScroll( wxScrollEvent& event ) { event.Skip(); }
		virtual void RecomputeColor( wxColourPickerEvent& event ) { event.Skip(); }
		virtual void OnSetDefaults( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnShowDefinitions( wxCommandEvent& event ) { event.Skip(); }


	public:

		SightDialogBase( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = _("Sight Properties"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize, long style = wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER );

		~SightDialogBase();

};

///////////////////////////////////////////////////////////////////////////////
/// Class DRShiftDialog
///////////////////////////////////////////////////////////////////////////////
class DRShiftDialog : public wxDialog
{
	private:

	protected:
		wxStaticText* m_staticText211;
		wxStaticText* m_staticText23;
		wxStaticText* m_staticText24;
		wxStaticText* m_staticText25;
		wxStdDialogButtonSizer* m_sdbSizer4;
		wxButton* m_sdbSizer4OK;
		wxButton* m_sdbSizer4Cancel;

		// Virtual event handlers, override them in your derived class
		virtual void Recompute( wxCommandEvent& event ) { event.Skip(); }


	public:
		wxTextCtrl* m_tShiftNm;
		wxTextCtrl* m_tShiftBearing;
		wxCheckBox* m_cbMagneticShiftBearing;

		DRShiftDialog( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = _("Dead Reckoning shift"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize, long style = wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER );

		~DRShiftDialog();

};

///////////////////////////////////////////////////////////////////////////////
/// Class FindBodyDialogBase
///////////////////////////////////////////////////////////////////////////////
class FindBodyDialogBase : public wxDialog
{
	private:

	protected:
		wxFlexGridSizer* m_Body;
		wxTextCtrl* m_tLatitude;
		wxTextCtrl* m_tLongitude;
		wxCheckBox* m_cbBoatPosition;
		wxTextCtrl* m_tAltitude;
		wxTextCtrl* m_tAzimuth;
		wxCheckBox* m_cbMagneticAzimuth;
		wxTextCtrl* m_tIntercept;
		wxCheckBox* m_cbTowards;
		wxCheckBox* m_cbAway;
		wxStdDialogButtonSizer* m_sFindDialogButton;
		wxButton* m_sFindDialogButtonOK;
		wxButton* m_sFindDialogButtonCancel;

		// Virtual event handlers, override them in your derived class
		virtual void OnUpdate( wxCommandEvent& event ) { event.Skip(); }
		virtual void RecomputeDMM( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnUpdateBoatPosition( wxCommandEvent& event ) { event.Skip(); }


	public:
		wxTextCtrl* m_tEstimatedHs;

		FindBodyDialogBase( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = _("Find Celestial Body"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize, long style = wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER );

		~FindBodyDialogBase();

};

///////////////////////////////////////////////////////////////////////////////
/// Class LunarResultsDialogBase
///////////////////////////////////////////////////////////////////////////////
class LunarResultsDialogBase : public wxDialog
{
	private:

	protected:
		wxStaticBoxSizer* m_Lunar;
		wxTextCtrl* m_tLDC;
		wxTextCtrl* m_tDateTimeRevised;
		wxTextCtrl* m_tDateTimeChange;
		wxTextCtrl* m_tLonRevised;
		wxTextCtrl* m_tLonError;
		wxTextCtrl* m_tPosError;
		wxStdDialogButtonSizer* m_sFindDialogButton;
		wxButton* m_sFindDialogButtonOK;

	public:

		LunarResultsDialogBase( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = _("Lunar Results"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize, long style = wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER );

		~LunarResultsDialogBase();

};

///////////////////////////////////////////////////////////////////////////////
/// Class InformationDialog
///////////////////////////////////////////////////////////////////////////////
class InformationDialog : public wxDialog
{
	private:

	protected:
		wxStdDialogButtonSizer* m_sdbSizer2;
		wxButton* m_sdbSizer2OK;

	public:
		wxHtmlWindow* m_htmlInformation;

		InformationDialog( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = wxEmptyString, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize( 560,400 ), long style = wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER );

		~InformationDialog();

};

///////////////////////////////////////////////////////////////////////////////
/// Class FixDialogBase
///////////////////////////////////////////////////////////////////////////////
class FixDialogBase : public wxDialog
{
	private:

	protected:
		wxStaticText* m_staticText26;
		wxTextCtrl* m_stLatitude;
		wxStaticText* m_staticText28;
		wxTextCtrl* m_stLongitude;
		wxStaticText* m_staticText32;
		wxTextCtrl* m_stFixError;
		wxStaticText* m_staticText34;
		wxSpinCtrl* m_sInitialLatitude;
		wxStaticText* m_staticText35;
		wxSpinCtrl* m_sInitialLongitude;
		wxStaticText* m_staticText36;
		wxComboBox* m_cbFixAlgorithm;
		wxButton* m_bGo;
		wxStdDialogButtonSizer* m_sdbSizer8;
		wxButton* m_sdbSizer8OK;

		// Virtual event handlers, override them in your derived class
		virtual void OnUpdateSpin( wxSpinEvent& event ) { event.Skip(); }
		virtual void OnUpdate( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnGo( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnClose( wxCommandEvent& event ) { event.Skip(); }


	public:

		FixDialogBase( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = _("Fix"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize, long style = wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER );

		~FixDialogBase();

};

///////////////////////////////////////////////////////////////////////////////
/// Class ClockCorrectionDialogBase
///////////////////////////////////////////////////////////////////////////////
class ClockCorrectionDialogBase : public wxDialog
{
	private:

	protected:
		wxStaticText* m_staticText361;
		wxStdDialogButtonSizer* m_sdbSizer7;
		wxButton* m_sdbSizer7OK;
		wxButton* m_sdbSizer7Cancel;

		// Virtual event handlers, override them in your derived class
		virtual void OnUpdate( wxSpinEvent& event ) { event.Skip(); }


	public:
		wxSpinCtrl* m_sClockCorrection;

		ClockCorrectionDialogBase( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = _("Clock Correction"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize, long style = wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER );

		~ClockCorrectionDialogBase();

};
