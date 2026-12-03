//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file OrbitFrameECEF.h
*  \brief Interface to the ECEF Satellite Coordinate System Class.
*  \author $Author: nilspace $
*  \version $Revision: 1.2 $
*  \date    $Date: 2003/05/20 17:47:59 $
*//////////////////////////////////////////////////////////////////////////////////////////////////
/* 
*
*/
//////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef __SSF_ORBIT_FRAME_ECEF_H__
#define __SSF_ORBIT_FRAME_ECEF_H__

#include "Rotation.h"
#include "OrbitFrame.h"

/*! \brief Earth-Centered, Earth-Fixed Satellite Coordinate System
* \ingroup OrbitFrames
*
* Simple ECEF frame: a single rotation about the IJK z-axis by the sidereal angle.
* Precession, nutation and polar motion are ignored.
* \f$\vec{r}_{ECEF} = R_{3}\left(\theta_{AST}\right)\vec{r}_{IJK}\f$
*/
class OrbitFrameECEF : public OrbitFrame
{
public:
    /*! \brief Constructor
        * @param _ApparentSiderealTime Apparent Sidereal Time (rad)
        */
    explicit OrbitFrameECEF(const double &_ApparentSiderealTime = 0.0)
        : OrbitFrame(), m_SiderealTime(_ApparentSiderealTime) {}
    virtual ~OrbitFrameECEF() {}

    /*! \brief Return the rotation \f$R^{IJK-ECEF}\f$, \f$R_{3}\left(-\theta_{AST}\right)\f$ */
    Rotation GetRotation2IJK() const   { return Rotation(R3(-m_SiderealTime)); }
    /*! \brief Return the rotation \f$R^{ECEF-IJK}\f$, \f$R_{3}\left(\theta_{AST}\right)\f$ */
    Rotation GetRotationFromIJK() const { return Rotation(R3(m_SiderealTime)); }

    /*! \brief Set the apparent sidereal time (rad) */
    void SetSiderealTime(const double &_ApparentSiderealTime) { m_SiderealTime = _ApparentSiderealTime; }
    /*! \brief Get the apparent sidereal time (rad) */
    double GetSiderealTime() const { return m_SiderealTime; }

    OrbitFrameECEF* NewPointer() { return new OrbitFrameECEF(); }
    OrbitFrameECEF* Clone()      { return new OrbitFrameECEF(m_SiderealTime); }

private:
    double m_SiderealTime; /*!< apparent sidereal time (rad) */
};

#endif

// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: OrbitFrameECEF.h,v $
*	Revision 1.2  2003/05/20 17:47:59  nilspace
*	Updated comments.
*	
*	Revision 1.1  2003/04/25 13:38:04  nilspace
*	Initial Submission.
*	
*
******************************************************************************/