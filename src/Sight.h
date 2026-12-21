/******************************************************************************
 *
 * Project:  OpenCPN
 * Purpose:  Celestial Navigation Support
 * Author:   Sean D'Epagnier
 *
 ***************************************************************************
 *   Copyright (C) 2013 by Sean D'Epagnier                                 *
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

#ifndef _CELESTIAL_NAVIGATION_SIGHT_H_
#define _CELESTIAL_NAVIGATION_SIGHT_H_

#include <list>
#ifdef __OCPN__ANDROID__
#include <functional>
#endif
#include <string>
#include <limits>
#include <memory>
#include <vector>
#include "pidc.h"
#include "LunarDistanceEngine.h"
#include "eclipse/dut1.h"
#include "HorizonPosition.h"
#include "SightOverlay.h"

#ifdef __MSVC__
#define _USE_MATH_DEFINES
#include <float.h>
#include <iostream>
#include <cmath>

#ifndef NAN
#define NAN std::numeric_limits<double>::quiet_NaN()
#endif

#ifndef INFINITY
#define INFINITY std::numeric_limits<double>::infinity()
#endif

#endif

WX_DECLARE_LIST(wxRealPoint, wxRealPointList);

//    Sight
//----------------------------------------------------------------------------

const wxString SightType[] = {_("Altitude"), _("Azimuth"), _("Lunar"),
                              _("Horizon")};

class Sight : public wxObject {
public:
  enum Type { ALTITUDE, AZIMUTH, LUNAR, HORIZON };
  enum HorizonEvent { SUNRISE, SUNSET };
  enum BodyLimb {
    LOWER = 0,
    LUNAR_NEAR = 0,
    CENTER = 1,
    LUNAR_FAR = 1,
    UPPER = 2
  };

  Sight();
  Sight(Type type, wxString body, BodyLimb bodylimb, wxDateTime datetime,
        double timecertainty, double measurement, double measurementcertainty
        , bool calculationOnly = false
        );

  ~Sight();

  void SetVisible(bool visible = true);  ///< set visibility and make points
                                         ///< selectable accordingly
  void SetSelected(bool selected = true);
  bool IsVisible() const { return m_bVisible; }
  bool IsCalculated() const { return m_bCalculated; }
  bool IsSelected() const { return m_bSelected; }

  void Recompute(double clock_offset);
  // Identity of a lunar search within an editor session, including its
  // external ephemeris inputs. Display settings do not affect the search.
  std::string LunarInputKey(double clockOffset) const;
  void InvalidateLunarResult(double clockOffset);
  void RebuildPolygons();

  wxString Alminac(wxDateTime time, double lat, double lon, double ghaast,
                   double rad, double SD, double HP);
  void RecomputeAltitude();
  void RecomputeAzimuth();
  void RecomputeLunar(int preferred_candidate = -1
#ifdef __OCPN__ANDROID__
                      , bool prepare_only = false
#endif
                      );
  int SelectLunarCandidate(int preferred_candidate = -1) const;
  // Rebuild the working for an already solved candidate without another search.
  void UpdateLunarReport(int preferred_candidate = -1);
  void RecomputeHorizon();

  void RebuildPolygonsAltitude();
  void RebuildPolygonsAzimuth();
  void RebuildPolygonsHorizon();

  double HorizonTrueBearing() const;
  bool HorizonBearingMatchesEvent() const;
  std::vector<horizon_position::Position> HorizonPositionCandidates();
  bool HorizonEstimatedPosition(double* lat, double* lon);
  wxString HorizonPositionSummary();
  wxString HorizonEventName() const;
  wxString HorizonMeasurementText() const;

  // Shared lunar input and forward model.  RecomputeLunar populates the
  // ephemeris callback; the sequence solver deliberately reuses it so single
  // and joint solutions cannot drift into different astronomical models.
  lunar_distance::Observation LunarObservation() const;
  const lunar_distance::EphemerisFunction& LunarEphemeris() const {
#ifdef __OCPN__ANDROID__
    // POBsoft (1985-2026): worker/candidate copies retain a callback whose
    // captured owner must be rebound before the temporary object is reused.
    if (m_LunarEphemeris && m_androidLunarEphemerisOwner != this) {
      auto* self = const_cast<Sight*>(this);
      const bool usesDe440 = m_LunarUsesDe440;
      const bool dut1Fallback = m_LunarDut1Fallback;
      self->RecomputeLunar(-1, true);
      self->m_LunarUsesDe440 = usesDe440;
      self->m_LunarDut1Fallback = dut1Fallback;
    }
#endif
    return m_LunarEphemeris;
  }

  bool m_bVisible;  // should this sight be drawn?
  bool m_bCalculated;
  bool m_bSelected;

  Type m_Type;
  wxString m_Body;
  bool m_IsStar;  // for stars, except the Sun
  bool m_IsPlanet;
  BodyLimb m_BodyLimb;

  wxDateTime m_DateTime;  // Time for the sight
  double m_TimeCertainty;
#ifdef __OCPN__ANDROID__
  bool m_androidLunarSearch = false;
  std::function<void()> m_androidCheckpoint;
  std::string m_androidLunarInputs;
  std::string m_androidLunarRetainedInputs;
#endif

  double m_Measurement;  // Measurement angle in degrees (NaN is valid for all)
  double m_MeasurementCertainty;
  double m_LunarMoonAltitude, m_LunarBodyAltitude;
  BodyLimb m_LunarMoonLimb, m_LunarBodyLimb;
  BodyLimb m_LunarBodyDistanceLimb;
  double m_LunarMoonAltitudeUncertainty;
  double m_LunarBodyAltitudeUncertainty;
  bool m_LunarSeparateTimes;
  bool m_LunarTimeIsWatch = false;
#ifdef __OCPN__ANDROID__
  double m_LunarMoonTimeOffsetSeconds;
  double m_LunarBodyTimeOffsetSeconds;
#else
  int m_LunarMoonTimeOffsetSeconds;
  int m_LunarBodyTimeOffsetSeconds;
#endif
  bool m_LunarMovingObserver;
  double m_LunarCourseTrue;
  double m_LunarSpeedKnots;

  double m_EyeHeight;         // Height above sea in meters
  double m_Temperature;       // Temperature in degrees celcius
  double m_Pressure;          // Pressure in millibars
  double m_IndexError;        // Sextant index error in arcminutes
  // Defaults to production's automatic DE440s/analytical selection.  The
  // standalone validation lab can disable DE440s for an A/B calculation.
  bool m_AllowDe440 = true;
  bool m_AllowCompact = true;
  bool m_BodyUsesCompact = false;
  wxString m_EphemerisFallbackReason;
  bool m_DipShort;            // DIP Short ?
  double m_DipShortDistance;  // DIP Short distance
  bool m_ArtificialHorizon;  // Reflected double angle
  bool m_BubbleHorizon = false;

  bool UsesBubbleHorizon() const {
    return m_Type == ALTITUDE && m_BubbleHorizon;
  }
  bool UsesDip() const { return !m_ArtificialHorizon && !UsesBubbleHorizon(); }
  double HorizonFactor() const { return m_ArtificialHorizon ? 2.0 : 1.0; }

  double m_ShiftNm;              // direction to move points
  double m_ShiftBearing;         // direction to move points
  bool m_bMagneticShiftBearing;  // use magnetic or true for shift

  wxString m_ColourName;
  wxString m_Remarks;  // Optional sight-log note; not used in calculations.
  wxColour m_Colour;  // Color of the sight

  virtual void Render(piDC* dc, PlugIn_ViewPort& pVP, double pix_per_mm,
                      const SightDisplayStyle& style = SightDisplayStyle());
  std::vector<std::pair<wxPoint, wxPoint>> ScreenSegments(PlugIn_ViewPort& vp);
  double ChartDistance(PlugIn_ViewPort& vp, const wxPoint& cursor);

  void BodyLocation(wxDateTime time, double* lat, double* lon, double* ghaash,
                    double* rad, double* dist, bool timeIsInstant = false,
                    bool useDe440 = true,
                    double dut1OverrideSeconds =
                        std::numeric_limits<double>::quiet_NaN(),
                    bool* usedDe440 = nullptr, bool* usedCompact = nullptr,
                    const std::shared_ptr<const eclipse::Dut1Table>* timeData = nullptr);
  void AltitudeAzimuth(double lat1, double lon1, double lat2, double lon2,
                       double* hc, double* zn);
  void EstimateHs(double hc, double* hs, double* error);
  // Uses the effective sight time, leaving the recorded observation unchanged.
  void CalculateAtDR(double* hc, double* zn);
  std::list<wxRealPoint> GetPoints();

  wxString m_CalcStr;

  wxDateTime m_CorrectedDateTime;

  /* for altitude */
  double m_ObservedAltitude; /* after all corrections are applied */

  /* for azimuth */
  bool m_bMagneticNorth;  // if azimuth angle is in magnetic coordinates

  /* for sunrise/sunset horizon events */
  HorizonEvent m_HorizonEvent;
  bool m_HorizonBearingProvided;
  bool m_HorizonBearingMagnetic;
  double m_HorizonBearing;
  double m_HorizonVariation;            // degrees, east positive
  double m_HorizonDeviation;            // degrees, east positive
  double m_HorizonBearingUncertainty;   // degrees
  double m_HorizonAltitudeUncertainty;  // arcminutes
  int m_HorizonQuality;                 // 0 clear, 1 hazy, 2 obstructed
  wxString m_HorizonTimeSource;
  std::vector<horizon_position::Position> m_HorizonPositions;

  /* for lunar */
  long m_TimeCorrection;
  double m_LDC;
  bool m_LunarSolutionValid;
  wxString m_LunarSolutionError;
  std::vector<lunar_distance::TimeCandidate> m_LunarCandidates;
  std::shared_ptr<const lunar_distance::SolveResult> m_LunarCalculation;
  lunar_distance::SolveOptions m_LunarSolveOptions;
  int m_LunarSelectedCandidate = -1;
  lunar_distance::PositionResult m_LunarPositionResult;
  int m_LunarSelectedPosition;
  bool m_LunarUsesDe440;
  bool m_LunarUsesCompact = false;
  bool m_LunarDut1Fallback = false;
  lunar_distance::EphemerisFunction m_LunarEphemeris;
#ifdef __OCPN__ANDROID__
  const Sight* m_androidLunarEphemerisOwner = nullptr;
#endif

  /* DR info */
  double m_DRLat;
  double m_DRLon;
  bool m_DRBoatPosition;
  bool m_DRMagneticAzimuth;

protected:
  double CalcAngle(wxRealPoint p1, wxRealPoint p2);
  double ComputeStepSize(double certainty, double stepsize, double min,
                         double max);

  wxRealPointList* MergePoints(wxRealPointList* p1, wxRealPointList* p2);
  wxRealPointList* ReduceToConvexPolygon(wxRealPointList* points);

  std::list<wxRealPointList*> polygons;
  wxRealPointList lines;

private:
  wxRealPoint DistancePoint(double altitude, double trace, double lat,
                            double lon);
  void BuildAltitudeLineOfPosition(double altitudemin, double altitudemax,
                                   double altitudestep, double tracestep,
                                   double timemin, double timemax,
                                   double timestep);
  bool BearingPoint(double altitude, double trace, double& rlat, double& rlon,
                    double& lasttrace, double& llat, double& llon, double lat,
                    double lon);
  void BuildBearingLineOfPosition(double altitudestep, double azimuthmin,
                                  double azimuthmax, double azimuthstep,
                                  double timemin, double timemax,
                                  double timestep);

  void DrawPolygon(PlugIn_ViewPort& VP, wxRealPointList& area, bool poly);

  piDC* m_dc;

  static int s_lastsightcolor;
};

double resolve_heading(double heading);
double resolve_heading_positive(double heading);

#endif
