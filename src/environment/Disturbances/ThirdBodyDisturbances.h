//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file ThirdBodyDisturbances.h
*  \brief Environmental disturbances due to Third Bodies.
*  \author $Author: rsharo $
*  \version $Revision: 1.2 $
*  \date    $Date: 2003/10/18 21:37:28 $
*//////////////////////////////////////////////////////////////////////////////////////////////////
/* 
*/
//////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef __OSESSAME_THIRDBODY_PERTUBATIONS_H__
#define __OSESSAME_THIRDBODY_PERTUBATIONS_H__
#include "matrix/Matrix.h"
#include "utils/Time.h"
#include "OrbitState.h"
#include "Attitude.h"
#include "Environment.h"
#include <vector>
using namespace std;
using namespace std;
using namespace O_SESSAME;

/*! \brief The third body force disturbance due to gravity.
* @ingroup EnvironmentForceFunctions
*
* The perturbing acceleration on a satellite orbiting a central body, due to a third body (for example
* the Moon or the Sun), is the difference between the third body's pull on the satellite (direct term) and
* its pull on the central body (indirect term):
\f[
\ddot{\vec{r}}_{3B} = \mu_{3}\left(\frac{\vec{r}_{sat,3}}{\left|\vec{r}_{sat,3}\right|^{3}} - \frac{\vec{r}_{\oplus,3}}{\left|\vec{r}_{\oplus,3}\right|^{3}}\right)
\f]
* where \f$\vec{r}_{\oplus,3}\f$ is the vector from the central body to the third body and
* \f$\vec{r}_{sat,3} = \vec{r}_{\oplus,3} - \vec{r}_{sat}\f$ is the vector from the satellite to the third body
* (Vallado, Fundamentals of Astrodynamics and Applications, section 8.6.3).
*
* The framework does not include planetary ephemerides, so the caller supplies the third body's position.
* For a moving third body, update the vector with EnvFunction::ChangeParameter() between propagation steps.
*
* @param _currentTime current simulation time
* @param _currentOrbitState current orbit state; the position must be in the same inertial frame and units (km) as the third-body vector
* @param _currentAttitudeState current attitude state (unused)
* @param _parameterList EnvFuncParamaterType parameter list for external variables: \n
*	[0] double* \f$\mu_{3}\f$, gravitational parameter of the third body (km^3/s^2) \n
*	[1] Vector* \f$\vec{r}_{\oplus,3}\f$, position of the third body relative to the central body (km)
* @return 3-element acceleration vector (km/s^2).
*/
inline Vector ThirdBodyForceDisturbance(const ssfTime &_currentTime, const OrbitState  &_currentOrbitState, const AttitudeState &_currentAttitudeState, const EnvFuncParamaterType &_parameterList)
{
    const double mu3 = *(reinterpret_cast<double*>(_parameterList[0]));
    const Vector CentralToThird = *(reinterpret_cast<Vector*>(_parameterList[1]));

    Vector Position(3);
    // GetState() returns the native representation (for example Keplerian elements); use position/velocity.
    Position(_) = _currentOrbitState.GetStateRepresentation()->GetPositionVelocity()(_(VectorIndexBase,VectorIndexBase+2));
    Vector SatToThird(3);
    SatToThird = CentralToThird - Position;

    Vector Accel(3);
    Accel = mu3 * (SatToThird / pow(norm2(SatToThird), 3) - CentralToThird / pow(norm2(CentralToThird), 3));
    return Accel;
}

#endif
// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: ThirdBodyDisturbances.h,v $
*	Revision 1.2  2003/10/18 21:37:28  rsharo
*	Removed "../utils" from all qmake project paths. Prepended "utils
*	/" to all #include directives for utils. Removed ".h" extensions from STL header
*	s and referenced STL components from "std::" namespace.  Overall, changed to be
*	more portable.
*	
*	Revision 1.1  2003/06/12 17:58:42  nilspace
*	Initial Submission.
*	
*	
******************************************************************************/
