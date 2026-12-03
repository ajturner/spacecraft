//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file Keplerian.cpp
 *  \brief Implementation of the Keplerian orbit state representation.
 *  \author $Author: simpliciter $
 *  \version $Revision: 1.10 $
 *  \date    $Date: 2003/05/23 19:28:32 $
 *//////////////////////////////////////////////////////////////////////////////////////////////////
/* 
 *
 */
//////////////////////////////////////////////////////////////////////////////////////////////////

#include "Keplerian.h"
#include <vector>
#include <cmath>
#include <cstdlib>
namespace O_SESSAME {

/*! \brief Default Deconstructor */
Keplerian::~Keplerian()
{
}


/*! \brief Return a pointer to a new instance of a Keplerian orbit state representation type.
 *
 *  This is used to request memory for a new instance of a Keplerian. It is necessary 
 *	when attempting to get a pointer from the abstract data type OrbitStateRepresentation 
 *	and the actual representation type isn't known.
 * @return a pointer to a new allocation of memory for the Keplerian object.
 */
Keplerian* Keplerian::NewPointer()
{
    return new Keplerian();
}


/*! \brief Return a pointer to a copy of the Keplerian orbit state representation instance.
 *
 *  This is used to request memory for a copy of this instance of Keplerian. It is necessary 
 *	when attempting to get a pointer from the abstract data type OrbitStateRepresentation 
 *	and the actual representation type isn't known.
 * @return a pointer to a copy of the Keplerian object.
 */
Keplerian* Keplerian::Clone()
{
    return new Keplerian(*this);
}


/*! \brief Create an initially empty Keplerian orbit state representation (Earth gravitational parameter). */
Keplerian::Keplerian() : m_OrbitalElements(NUM_KEPLERIAN_ELEMENTS), m_mu(KEPLERIAN_DEFAULT_MU)
{
    m_OrbitalElements.setToValue(0.0);
}

/*! Create a Keplerian orbit state representation from a vector of orbital elements.
 * @param _Elements vector of Keplerian elements [a, e, i, \f$\Omega\f$, \f$\omega\f$, \f$\nu\f$] (km, -, rad, rad, rad, rad)
 */
Keplerian::Keplerian(const Vector& _Elements) : m_OrbitalElements(NUM_KEPLERIAN_ELEMENTS), m_mu(KEPLERIAN_DEFAULT_MU)
{
    SetState(_Elements);
}

Keplerian::Keplerian(const Vector& _Elements, const double& _mu) : m_OrbitalElements(NUM_KEPLERIAN_ELEMENTS), m_mu(_mu)
{
    SetState(_Elements);
}

namespace {
    const double TWO_PI = 2.0 * M_PI;

    /* Wrap an angle into [0, 2pi). */
    inline double WrapTwoPi(double _angle)
    {
        double a = fmod(_angle, TWO_PI);
        if (a < 0) a += TWO_PI;
        return a;
    }

    inline double Dot3(const double* a, const double* b) { return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]; }
    inline void Cross3(const double* a, const double* b, double* c)
    {
        c[0] = a[1]*b[2] - a[2]*b[1];
        c[1] = a[2]*b[0] - a[0]*b[2];
        c[2] = a[0]*b[1] - a[1]*b[0];
    }
    inline double Norm3(const double* a) { return sqrt(Dot3(a, a)); }

    /* Signed angle from unit vector _from to vector _to, measured positive about unit normal _axis. */
    inline double PlaneAngle(const double* _from, const double* _to, const double* _axis)
    {
        double c[3];
        Cross3(_from, _to, c);
        return atan2(Dot3(_axis, c), Dot3(_from, _to));
    }

    /* Perifocal-to-inertial unit vectors P and Q for the given angles. */
    inline void PerifocalBasis(double _raan, double _inc, double _argp, double* P, double* Q)
    {
        const double cO = cos(_raan), sO = sin(_raan);
        const double ci = cos(_inc),  si = sin(_inc);
        const double cw = cos(_argp), sw = sin(_argp);
        P[0] =  cO*cw - sO*sw*ci;  P[1] =  sO*cw + cO*sw*ci;  P[2] = sw*si;
        Q[0] = -cO*sw - sO*cw*ci;  Q[1] = -sO*sw + cO*cw*ci;  Q[2] = cw*si;
    }
}

/*! \brief Set the Keplerian representation by converting the position and velocity vectors in inertial coordinates.
 *
 * Implements the classical RV2COE conversion (Vallado, <i>Fundamentals of Astrodynamics and Applications</i>,
 * Algorithm 9). Quadrants are resolved with atan2 rather than acos plus sign tests.
 *
 * Special cases follow the framework's convention so that GetPositionVelocity() always recovers the input state:
 * - circular inclined: \f$\omega = 0\f$ and the stored true anomaly is the argument of latitude \f$u\f$;
 * - elliptical equatorial: \f$\Omega = 0\f$ and the stored argument of perigee is the longitude of periapsis;
 * - circular equatorial: \f$\Omega = \omega = 0\f$ and the stored true anomaly is the true longitude.
 *
 * @param _Position 3-element position vector in inertial (IJK) coordinates (km)
 * @param _Velocity 3-element velocity vector in inertial (IJK) coordinates (km/s)
 */
void Keplerian::SetPositionVelocity(const Vector& _Position, const Vector& _Velocity)
{
    const double r[3] = { _Position(VectorIndexBase), _Position(VectorIndexBase+1), _Position(VectorIndexBase+2) };
    const double v[3] = { _Velocity(VectorIndexBase), _Velocity(VectorIndexBase+1), _Velocity(VectorIndexBase+2) };
    const double rMag = Norm3(r);
    const double vMag = Norm3(v);
    const double rDotV = Dot3(r, v);

    // Angular momentum and its unit vector
    double h[3];
    Cross3(r, v, h);
    const double hMag = Norm3(h);
    const double hHat[3] = { h[0]/hMag, h[1]/hMag, h[2]/hMag };

    // Eccentricity vector: e = ((v^2 - mu/r) r - (r.v) v) / mu
    double eVec[3];
    for (int k = 0; k < 3; ++k)
        eVec[k] = ((vMag*vMag - m_mu/rMag) * r[k] - rDotV * v[k]) / m_mu;
    const double e = Norm3(eVec);

    // Specific mechanical energy and semimajor axis
    const double energy = vMag*vMag/2.0 - m_mu/rMag;
    m_OrbitalElements(SEMIMAJOR_AXIS) = -m_mu / (2.0 * energy);
    m_OrbitalElements(ECCENTRICITY) = e;

    // Inclination
    double cosInc = hHat[2];
    if (cosInc > 1.0) cosInc = 1.0;
    if (cosInc < -1.0) cosInc = -1.0;
    const double inc = acos(cosInc);
    m_OrbitalElements(INCLINATION) = inc;

    const bool circular   = (e < KEPLERIAN_SMALL);
    const bool equatorial = (inc < KEPLERIAN_SMALL) || (fabs(inc - M_PI) < KEPLERIAN_SMALL);

    // Line of nodes (unit). For equatorial orbits it is undefined; use the I axis (Omega = 0).
    double nHat[3] = { 1.0, 0.0, 0.0 };
    double raan = 0.0;
    if (!equatorial)
    {
        const double n[3] = { -h[1], h[0], 0.0 };   // K x h
        const double nMag = Norm3(n);
        nHat[0] = n[0]/nMag; nHat[1] = n[1]/nMag; nHat[2] = 0.0;
        raan = WrapTwoPi(atan2(n[1], n[0]));
    }
    m_OrbitalElements(LONG_ASC_NODE) = raan;

    // Argument of perigee, measured from the node line in the orbit plane. Zero for circular orbits.
    double argp = 0.0;
    if (!circular)
        argp = WrapTwoPi(PlaneAngle(nHat, eVec, hHat));
    m_OrbitalElements(ARG_PERIGEE) = argp;

    // True anomaly measured from the perigee direction P (or from the node line when circular).
    double hxn[3];
    Cross3(hHat, nHat, hxn);
    const double P[3] = { cos(argp)*nHat[0] + sin(argp)*hxn[0],
                          cos(argp)*nHat[1] + sin(argp)*hxn[1],
                          cos(argp)*nHat[2] + sin(argp)*hxn[2] };
    m_OrbitalElements(TRUE_ANOMALY) = WrapTwoPi(PlaneAngle(P, r, hHat));
    return;
}

/*! \brief Set the Keplerian representation by converting the position and velocity vector given in inertial coordinates.
 * @param _PositionVelocity 6-element vector [r; v] in inertial (IJK) coordinates (km, km/s)
 */
void Keplerian::SetPositionVelocity(const Vector& _PositionVelocity)
{
    Vector Pos(3); Pos(_) = _PositionVelocity(_(VectorIndexBase, VectorIndexBase+2));
    Vector Vel(3); Vel(_) = _PositionVelocity(_(VectorIndexBase+3, VectorIndexBase+5));
    SetPositionVelocity(Pos, Vel);
}

/*! \brief Set the Keplerian representation by converting the position and velocity vectors given in the frame _OrbFrame.
 * @param _Position 3-element position vector in _OrbFrame (km)
 * @param _Velocity 3-element velocity vector in _OrbFrame (km/s)
 * @param _OrbFrame frame the vectors are expressed in
 */
void Keplerian::SetPositionVelocity(const Vector& _Position, const Vector& _Velocity, const OrbitFrame& _OrbFrame)
{
    Vector Position = _OrbFrame.GetRotation2IJK() * _Position;
    Vector Velocity = _OrbFrame.GetRotation2IJK() * _Velocity;
    SetPositionVelocity(Position, Velocity);
}

/*! \brief Set the Keplerian representation by converting the position and velocity vector given in the frame _OrbFrame.
 * @param _PositionVelocity 6-element vector [r; v] in _OrbFrame (km, km/s)
 * @param _OrbFrame frame the vector is expressed in
 */
void Keplerian::SetPositionVelocity(const Vector& _PositionVelocity, const OrbitFrame& _OrbFrame)
{
    Vector Pos(3); Pos(_) = _PositionVelocity(_(VectorIndexBase, VectorIndexBase+2));
    Vector Vel(3); Vel(_) = _PositionVelocity(_(VectorIndexBase+3, VectorIndexBase+5));
    SetPositionVelocity(Pos, Vel, _OrbFrame);
}

/*! \brief Return by reference the position and velocity vectors in the inertial (IJK) frame.
 *
 * Implements COE2RV (Vallado, Algorithm 10): the state is formed in the perifocal (PQW) frame
 * and rotated to IJK by \f$R_3(-\Omega)R_1(-i)R_3(-\omega)\f$.
 * @param _Position 3-element position vector (km), output
 * @param _Velocity 3-element velocity vector (km/s), output
 */
void Keplerian::GetPositionVelocity(Vector& _Position, Vector& _Velocity) const
{
    const double p  = GetSemiParameter();
    const double e  = GetEccentricity();
    const double nu = GetTrueAnomaly();
    const double rMag = p / (1.0 + e*cos(nu));
    const double rP = rMag * cos(nu);
    const double rQ = rMag * sin(nu);
    const double vScale = sqrt(m_mu / p);
    const double vP = -vScale * sin(nu);
    const double vQ =  vScale * (e + cos(nu));

    double P[3], Q[3];
    PerifocalBasis(GetLongAscNode(), GetInclination(), GetArgPerigee(), P, Q);

    if (_Position.getIndexCount() != 3) _Position.initialize(3);
    if (_Velocity.getIndexCount() != 3) _Velocity.initialize(3);
    for (int k = 0; k < 3; ++k)
    {
        _Position(VectorIndexBase + k) = rP*P[k] + rQ*Q[k];
        _Velocity(VectorIndexBase + k) = vP*P[k] + vQ*Q[k];
    }
    return;
}

/*! \brief Convert the Keplerian orbit representation to position and velocity in the inertial (IJK) frame.
 * @return 6-element vector [r; v] (km, km/s)
 */
Vector Keplerian::GetPositionVelocity() const
{
    Vector Pos(3), Vel(3);
    GetPositionVelocity(Pos, Vel);
    Vector rv(6);
    rv(_(VectorIndexBase, VectorIndexBase+2)) = Pos;
    rv(_(VectorIndexBase+3, VectorIndexBase+5)) = Vel;
    return rv;
}

/*! \brief Convert the Keplerian orbit representation to position and velocity vectors in the specified frame.
 * @param _TargetOrbFrame frame in which to express the output
 * @return 6-element vector [r; v] (km, km/s)
 */
Vector Keplerian::GetPositionVelocity(const OrbitFrame& _TargetOrbFrame) const
{
    Vector rv = GetPositionVelocity();
    Vector Pos(3); Pos(_) = rv(_(VectorIndexBase, VectorIndexBase+2));
    Vector Vel(3); Vel(_) = rv(_(VectorIndexBase+3, VectorIndexBase+5));
    rv(_(VectorIndexBase, VectorIndexBase+2))   = _TargetOrbFrame.GetRotationFromIJK() * Pos;
    rv(_(VectorIndexBase+3, VectorIndexBase+5)) = _TargetOrbFrame.GetRotationFromIJK() * Vel;
    return rv;
}

/*! \brief Return by reference the position and velocity vectors in the specified frame.
 * @param _Position 3-element position vector (km), output
 * @param _Velocity 3-element velocity vector (km/s), output
 * @param _TargetOrbFrame frame in which to express the output
 */
void Keplerian::GetPositionVelocity(Vector& _Position, Vector& _Velocity, const OrbitFrame& _TargetOrbFrame) const
{
    GetPositionVelocity(_Position, _Velocity);
    _Position = _TargetOrbFrame.GetRotationFromIJK() * _Position;
    _Velocity = _TargetOrbFrame.GetRotationFromIJK() * _Velocity;
    return;
}

/*! \brief Solves Kepler's Equation in order to compute eccentric anomaly (E) from mean anomaly (M) and eccentricity (e).
 *
 * Newton-Raphson iteration on \f$f(E) = E - e\sin E - M\f$, valid for elliptical orbits (0 <= e < 1).
 * @param _MeanAnomaly mean anomaly M (rad)
 * @return eccentric anomaly E (rad), in the same revolution as the wrapped M, [0, 2pi)
 */
double Keplerian::GetEccentricAnomalyFromMeanAnomaly(const double& _MeanAnomaly)
{
    const double tolerance = 1e-12;
    const int maxIterations = 50;
    const double e = m_OrbitalElements(ECCENTRICITY);
    const double M = WrapTwoPi(_MeanAnomaly);

    // Starting guess (Vallado): E = M + e for M in (pi, 2pi) or (-pi, 0) branches, else M - e; use pi for high e.
    double E = (e < 0.8) ? M : M_PI;
    for (int ii = 0; ii < maxIterations; ++ii)
    {
        const double dE = (E - e*sin(E) - M) / (1.0 - e*cos(E));
        E -= dE;
        if (fabs(dE) < tolerance)
            break;
    }
    return E;
}

/*! \brief Calculates true anomaly (\f$\nu\f$) from eccentric anomaly (E) and stores it in the element set.
 *
 * \f$\nu = 2\,\mathrm{atan2}\left(\sqrt{1+e}\sin\frac{E}{2},\ \sqrt{1-e}\cos\frac{E}{2}\right)\f$, wrapped to [0, 2pi).
 * @param _EccentricAnomaly eccentric anomaly E (rad)
 */
void Keplerian::GetTrueAnomalyFromEccentricAnomaly(const double& _EccentricAnomaly)
{
    const double e = m_OrbitalElements(ECCENTRICITY);
    const double nu = 2.0 * atan2(sqrt(1.0 + e) * sin(_EccentricAnomaly / 2.0),
                                  sqrt(1.0 - e) * cos(_EccentricAnomaly / 2.0));
    m_OrbitalElements(TRUE_ANOMALY) = WrapTwoPi(nu);
    return;
}

namespace {
    /* Strip trailing carriage return / whitespace. */
    inline string TrimRight(const string& _s)
    {
        string::size_type end = _s.find_last_not_of(" \r\n\t");
        return (end == string::npos) ? string() : _s.substr(0, end + 1);
    }

    /* Return the 1-based, inclusive column range [_first, _last] of a TLE line ("" if the line is short). */
    inline string Columns(const string& _line, int _first, int _last)
    {
        if (static_cast<int>(_line.size()) < _first) return string();
        return _line.substr(_first - 1, _last - _first + 1);
    }

    inline double ToDouble(const string& _s)
    {
        string t = TrimRight(_s);
        string::size_type start = t.find_first_not_of(' ');
        if (start == string::npos) return 0.0;
        return atof(t.c_str() + start);
    }

    inline int ToInt(const string& _s) { return static_cast<int>(ToDouble(_s)); }

    /* Parse a TLE "assumed decimal point" field such as " 12345-3" or "-11606-4" => +/-0.12345e-3. */
    inline double AssumedDecimalExponent(const string& _field)
    {
        string f = _field;
        while (f.size() < 8) f += ' ';
        const double sign = (f[0] == '-') ? -1.0 : 1.0;
        const double mantissa = ToDouble("0." + f.substr(1, 5));
        const int exponent = ToInt(f.substr(6, 2));
        return sign * mantissa * pow(10.0, exponent);
    }
}

/*! \brief Parses a two line element set and updates the orbital elements.
 *
 * The parser reads the fixed columns defined by the NORAD TLE format. The input may contain a
 * name line ("line zero") followed by lines 1 and 2, or just lines 1 and 2, separated by newlines.
 *
 * The semimajor axis is computed from the mean motion with \f$a = (\mu / n^2)^{1/3}\f$ and the true anomaly
 * from the mean anomaly by solving Kepler's equation.
 *
 * \warning TLE elements are SGP4 mean elements. Using them directly as osculating two-body elements is an
 * approximation (errors of several km in LEO). Use an SGP4 propagator when accuracy matters.
 *
 * @param _TwoLineElementSet two (or three) line element set text
 * @return the non-element data of the TLE. tleStruct::epochYear is the full four-digit year,
 *         tleStruct::meanMotion is in revolutions per day, and angles are in radians.
 */
tleStruct Keplerian::ReadTwoLineElementSet(const string& _TwoLineElementSet)
{
    // Split into lines
    vector<string> lines;
    string::size_type start = 0;
    while (start <= _TwoLineElementSet.size())
    {
        string::size_type end = _TwoLineElementSet.find('\n', start);
        if (end == string::npos) end = _TwoLineElementSet.size();
        string line = TrimRight(_TwoLineElementSet.substr(start, end - start));
        if (!line.empty()) lines.push_back(line);
        start = end + 1;
    }

    string LineZero, LineOne, LineTwo;
    for (vector<string>::size_type ii = 0; ii < lines.size(); ++ii)
    {
        if (lines[ii].size() > 1 && lines[ii][0] == '1' && lines[ii][1] == ' ' && LineOne.empty())
            LineOne = lines[ii];
        else if (lines[ii].size() > 1 && lines[ii][0] == '2' && lines[ii][1] == ' ' && !LineOne.empty())
            LineTwo = lines[ii];
        else if (LineOne.empty())
            LineZero = lines[ii];
    }

    m_tleData.satName = TrimRight(LineZero.substr(0, 24));

    // ---- Line 1 ----
    m_tleData.satNumber          = ToInt(Columns(LineOne, 3, 7));
    m_tleData.satClassification  = (LineOne.size() >= 8) ? LineOne[7] : 'U';
    m_tleData.launchYear         = ToInt(Columns(LineOne, 10, 11));
    m_tleData.launchNumber       = ToInt(Columns(LineOne, 12, 14));
    m_tleData.launchPiece        = TrimRight(Columns(LineOne, 15, 17));
    const int epochYY            = ToInt(Columns(LineOne, 19, 20));
    m_tleData.epochYear          = (epochYY < 57) ? 2000 + epochYY : 1900 + epochYY;
    m_tleData.epochDay           = ToDouble(Columns(LineOne, 21, 32));
    m_tleData.meanmotion1stDeriv = ToDouble(Columns(LineOne, 34, 43));
    m_tleData.meanmotion2ndDeriv = AssumedDecimalExponent(Columns(LineOne, 45, 52));
    m_tleData.bstarDrag          = AssumedDecimalExponent(Columns(LineOne, 54, 61));
    m_tleData.ephemerisType      = ToInt(Columns(LineOne, 63, 63));
    m_tleData.elementNumber      = ToInt(Columns(LineOne, 65, 68));
    m_tleData.checksumLine1      = ToInt(Columns(LineOne, 69, 69));

    // ---- Line 2 ----
    m_OrbitalElements(INCLINATION)   = ToDouble(Columns(LineTwo, 9, 16))  * M_PI / 180.0;
    m_OrbitalElements(LONG_ASC_NODE) = ToDouble(Columns(LineTwo, 18, 25)) * M_PI / 180.0;
    m_OrbitalElements(ECCENTRICITY)  = ToDouble("0." + Columns(LineTwo, 27, 33));
    m_OrbitalElements(ARG_PERIGEE)   = ToDouble(Columns(LineTwo, 35, 42)) * M_PI / 180.0;
    m_tleData.meanAnomaly            = ToDouble(Columns(LineTwo, 44, 51)) * M_PI / 180.0;
    m_tleData.meanMotion             = ToDouble(Columns(LineTwo, 53, 63));      // rev/day
    m_tleData.revolutionNumber       = ToInt(Columns(LineTwo, 64, 68));
    m_tleData.checksumLine2          = ToInt(Columns(LineTwo, 69, 69));

    const double meanMotionRadPerSec = m_tleData.meanMotion * 2.0 * M_PI / 86400.0;
    m_OrbitalElements(SEMIMAJOR_AXIS) = pow(m_mu / (meanMotionRadPerSec * meanMotionRadPerSec), 1.0/3.0);

    m_tleData.eccentricAnomaly = GetEccentricAnomalyFromMeanAnomaly(m_tleData.meanAnomaly);
    GetTrueAnomalyFromEccentricAnomaly(m_tleData.eccentricAnomaly);

    return m_tleData;
}

/* ********* DEPRECATED FUNCTIONS ********* */



/*! \brief Set the vector of the representation's state vector.
 * \warning Deprecated - Do Not Use - will be moved internally
 */
void Keplerian::SetState(const Vector& _Elements)
{
    m_OrbitalElements.initialize(_Elements);
    return;
}


/*! \brief Return a vector of the representation's state vector.
 * \warning Deprecated - Do Not Use - will be moved internally
 */
Vector Keplerian::GetState() const
{
    return m_OrbitalElements;
}


/*! \brief Return a vector by reference of the representation's state vector.
 * \warning Deprecated - Do Not Use - will be moved internally
 */
void Keplerian::GetState(Vector& _Elements) const
{
    _Elements = m_OrbitalElements;
    return;
}




} // close namespace O_SESSAME

// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: Keplerian.cpp,v $
*	Revision 1.10  2003/05/23 19:28:32  simpliciter
*	Moved comments from header file, basic housekeeping.
*	
*	Revision 1.9  2003/05/20 20:49:05  simpliciter
*	Added new functions for parsing TLEs:
*	 - GetEccentricAnomalyFromMeanAnomaly,
*	 - GetTrueAnomalyFromEccentricAnomaly,
*	 - ReadTwoLineElementSet.
*	
*	Revision 1.8  2003/05/15 21:00:44  nilspace
*	Added SetPositionVelocity(Vector) function implementation.
*	
*	Revision 1.7  2003/05/05 20:46:37  nilspace
*	Added inertial Get/SetPositionVelocity to conform to new OrbitStateRepresentation abstract class.
*	
*	Revision 1.6  2003/04/29 18:48:30  nilspace
*	Added NewPointer and Clone functions to help in getting the correct memory allocation.
*	
*	Revision 1.5  2003/04/24 21:14:23  nilspace
*	const'd all Get() functions.
*	
*	Revision 1.4  2003/04/24 20:10:46  nilspace
*	const'd all Get() functions.
*	
*	Revision 1.3  2003/04/23 18:52:28  nilspace
*	Updated to call correct OrbitFrame::GetRotation calls.
*	Added temporary PI and MU values.
*	Added K_Vector Values.
*	
*	Revision 1.2  2003/04/22 18:06:07  nilspace
*	Added math for Matthew Berry.
*	
*	Revision 1.1  2003/04/08 22:47:35  nilspace
*	Initial Submission.
*	
******************************************************************************/
