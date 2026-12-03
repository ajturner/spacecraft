//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file SimpleAerodynamicDisturbances.h
*  \brief Simple atmospheric drag disturbance model.
*
*  This file was missing from the SourceForge import. It is a reconstruction written in 2026 so the
*  HokieSat and testInterface examples build again. It follows the parameter order those examples use
*  ([ballistic coefficient, density]) and the drag equation in Vallado, section 8.6.2.
*//////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef __OSESSAME_SIMPLE_AERODYNAMIC_DISTURBANCES_H__
#define __OSESSAME_SIMPLE_AERODYNAMIC_DISTURBANCES_H__

#include "matrix/Matrix.h"
#include "utils/Time.h"
#include "OrbitState.h"
#include "Attitude.h"
#include "Environment.h"
#include <vector>
#include <cmath>

namespace O_SESSAME {

/*! Mean rotation rate of the Earth used for the co-rotating atmosphere [rad/s]. */
const double SIMPLE_DRAG_EARTH_ROTATION_RATE = 7.292115e-5;

/*! \brief Drag acceleration for a given state and atmosphere.
* @ingroup EnvironmentForceFunctions
*
\f[
\ddot{\vec{r}}_{drag} = -\frac{1}{2}\frac{\rho}{BC}\left|\vec{v}_{rel}\right|\vec{v}_{rel},
\qquad \vec{v}_{rel} = \vec{v} - \vec{\omega}_{\oplus}\times\vec{r},
\qquad BC = \frac{m}{C_{D}A}
\f]
* The atmosphere is assumed to rotate with the central body about the inertial z axis.
* @param _Position inertial position (km)
* @param _Velocity inertial velocity (km/s)
* @param _Density atmospheric density (kg/m^3)
* @param _BallisticCoefficient ballistic coefficient \f$m/(C_{D}A)\f$ (kg/m^2)
* @param _RotationRate rotation rate of the atmosphere about the z axis (rad/s); 0 for a non-rotating atmosphere
* @return acceleration (km/s^2)
*/
inline Vector SimpleDragAcceleration(const Vector& _Position, const Vector& _Velocity,
                                     const double& _Density, const double& _BallisticCoefficient,
                                     const double& _RotationRate = SIMPLE_DRAG_EARTH_ROTATION_RATE)
{
    Vector Vrel(3);
    Vrel(VectorIndexBase+0) = _Velocity(VectorIndexBase+0) + _RotationRate * _Position(VectorIndexBase+1);
    Vrel(VectorIndexBase+1) = _Velocity(VectorIndexBase+1) - _RotationRate * _Position(VectorIndexBase+0);
    Vrel(VectorIndexBase+2) = _Velocity(VectorIndexBase+2);
    const double VrelMag = norm2(Vrel);   // km/s

    // a [m/s^2] = 0.5 rho (1000 |v|)^2 / BC ; in km/s^2 that is 0.5 rho |v| * 1000 / BC * |v|.
    Vector Accel(3);
    Accel = -0.5 * _Density * VrelMag * 1000.0 / _BallisticCoefficient * Vrel;
    return Accel;
}

/*! \brief Environment force function for simple atmospheric drag with constant density.
* @ingroup EnvironmentForceFunctions
*
* @param _currentTime current simulation time
* @param _currentOrbitState current orbit state (inertial position and velocity, km and km/s)
* @param _currentAttitudeState current attitude state (unused)
* @param _parameterList EnvFuncParamaterType parameter list: \n
*	[0] double* ballistic coefficient \f$m/(C_{D}A)\f$ (kg/m^2) \n
*	[1] double* atmospheric density \f$\rho\f$ (kg/m^3) \n
*	[2] double* (optional) atmosphere rotation rate (rad/s); defaults to the Earth's rate
* @return 3-element acceleration vector (km/s^2). Like the other environment "force" functions,
*	the returned value is an acceleration.
*/
inline Vector SimpleAerodynamicDragForce(const ssfTime &_currentTime, const OrbitState &_currentOrbitState,
                                         const AttitudeState &_currentAttitudeState, const EnvFuncParamaterType &_parameterList)
{
    const double BC  = *(reinterpret_cast<double*>(_parameterList[0]));
    const double rho = *(reinterpret_cast<double*>(_parameterList[1]));
    double omega = SIMPLE_DRAG_EARTH_ROTATION_RATE;
    if (_parameterList.size() > 2 && _parameterList[2] != 0)
        omega = *(reinterpret_cast<double*>(_parameterList[2]));

    // GetState() returns the native representation (for example Keplerian elements); use position/velocity.
    Vector PosVel = _currentOrbitState.GetStateRepresentation()->GetPositionVelocity();
    Vector Position(3); Position(_) = PosVel(_(VectorIndexBase,   VectorIndexBase+2));
    Vector Velocity(3); Velocity(_) = PosVel(_(VectorIndexBase+3, VectorIndexBase+5));
    return SimpleDragAcceleration(Position, Velocity, rho, BC, omega);
}

} // close namespace O_SESSAME

#endif
