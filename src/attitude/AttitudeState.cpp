//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file AttitudeState.cpp
*  \brief Implementation of the Attitude State Interface Class.
*  \author $Author: nilspace $
*  \version $Revision: 1.5 $
*  \date    $Date: 2003/06/12 23:07:08 $
*//////////////////////////////////////////////////////////////////////////////////////////////////
/* 
*
*/
//////////////////////////////////////////////////////////////////////////////////////////////////

#include "AttitudeState.h"
#include "orbitstaterep/Keplerian.h"
#include "OrbitState.h"
namespace O_SESSAME {
AttitudeState::AttitudeState() : m_AngularVelocity(3), m_pAttitudeFrame(NULL)
{

}
AttitudeState::~AttitudeState()
{
    /*! \todo delete AttitudeState data members */
/*
    if(m_pAttitudeFrame)
        delete m_pAttitudeFrame;*/
}
AttitudeState::AttitudeState(const Rotation &_Rot, AttitudeFrame* _pAttFrame)
    : m_AngularVelocity(3), m_pAttitudeFrame(NULL)
{
    SetRotation(_Rot);
    SetAttitudeFrame(_pAttFrame);
}

AttitudeState::AttitudeState(const Rotation &_Rot, const Vector &_AngVel, AttitudeFrame* _pAttFrame)
    : m_AngularVelocity(3), m_pAttitudeFrame(NULL)
{
    SetRotation(_Rot);
    SetAngularVelocity(_AngVel);
    SetAttitudeFrame(_pAttFrame);
}
void AttitudeState::SetAttitudeFrame(AttitudeFrame* _pNewAttitudeFrame)
{ /** \todo add conversion of Rotation to the new frame */
    m_pAttitudeFrame = _pNewAttitudeFrame;
    return;
}

AttitudeFrame* AttitudeState::GetAttitudeFrame() const
{
    return m_pAttitudeFrame;
}

void AttitudeState::SetRotation(const Rotation &_Rot)
{
    m_AttitudeRotation = _Rot;
}

void AttitudeState::SetRotation(const Rotation &_Rot,  AttitudeFrame* _pAttFrame)
{
    SetRotation(_Rot);
    SetAttitudeFrame(_pAttFrame);
}

Rotation AttitudeState::GetRotation() const
{
    return m_AttitudeRotation;
}

void AttitudeState::SetState(const Rotation& _Rotation, const Vector& _AngVel, AttitudeFrame* _attFrame)
{
    SetRotation(_Rotation);
    SetAngularVelocity(_AngVel);
    if(_attFrame)
        SetAttitudeFrame(_attFrame);
    return;
}


Vector AttitudeState::GetState(const RotationType& _rotType, AttitudeFrame* _attFrame, const int& _Sequence) const
{
    Vector rotOutput = GetRotation().GetRotation(_rotType, _Sequence);
    Vector output(rotOutput.getIndexBound() + m_AngularVelocity.getIndexBound());
    output(_(VectorIndexBase, VectorIndexBase + rotOutput.getIndexBound() - 1)) = rotOutput(_);
    output(_(VectorIndexBase + rotOutput.getIndexBound(), VectorIndexBase + rotOutput.getIndexBound() + m_AngularVelocity.getIndexBound() - 1)) = m_AngularVelocity(_); 
    return output;
}

void AttitudeState::SetAngularVelocity(const Vector &_angVel)
{
    m_AngularVelocity = _angVel;
}

Vector AttitudeState::GetAngularVelocity() const
{
    return m_AngularVelocity;
}

Rotation AttitudeState::GetRotation2Orbital(const OrbitState& _orbState) const 
{
    // Orbital (LVLH) frame as in Hughes, Spacecraft Attitude Dynamics: o3 points to nadir (-r),
    // o2 along the negative orbit normal (-h), and o1 = o2 x o3 completes the triad (along the
    // velocity for a circular orbit). R_OI has rows o1, o2, o3 expressed in inertial coordinates.
    //
    // The 2003 version used R3(Omega) R1(i) R3(omega), which is the perifocal frame: it ignores
    // the true anomaly, so it does not follow the satellite, and it was composed without the
    // transpose. The gravity-gradient torque depends on this rotation.
    const Vector pv = _orbState.GetStateRepresentation()->GetPositionVelocity();
    const double r[3] = { pv(VectorIndexBase+0), pv(VectorIndexBase+1), pv(VectorIndexBase+2) };
    const double v[3] = { pv(VectorIndexBase+3), pv(VectorIndexBase+4), pv(VectorIndexBase+5) };
    const double h[3] = { r[1]*v[2] - r[2]*v[1], r[2]*v[0] - r[0]*v[2], r[0]*v[1] - r[1]*v[0] };
    const double rMag = sqrt(r[0]*r[0] + r[1]*r[1] + r[2]*r[2]);
    const double hMag = sqrt(h[0]*h[0] + h[1]*h[1] + h[2]*h[2]);
    double o3[3], o2[3], o1[3];
    for (int k = 0; k < 3; ++k) { o3[k] = -r[k] / rMag; o2[k] = -h[k] / hMag; }
    o1[0] = o2[1]*o3[2] - o2[2]*o3[1];
    o1[1] = o2[2]*o3[0] - o2[0]*o3[2];
    o1[2] = o2[0]*o3[1] - o2[1]*o3[0];

    Matrix ROI(3,3);
    for (int k = 0; k < 3; ++k)
    {
        ROI(MatrixIndexBase+0, MatrixIndexBase+k) = o1[k];
        ROI(MatrixIndexBase+1, MatrixIndexBase+k) = o2[k];
        ROI(MatrixIndexBase+2, MatrixIndexBase+k) = o3[k];
    }
    // R_BO = R_BI * R_IO = R_BI * R_OI^T. Its third column is the nadir direction in body axes.
    return Rotation(GetRotation().GetDCM() * DirectionCosineMatrix(~ROI));
}

} // close namespace O_SESSAME
// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: AttitudeState.cpp,v $
*	Revision 1.5  2003/06/12 23:07:08  nilspace
*	Fixed to calculate Orbital rotation.
*	
*	Revision 1.4  2003/04/27 22:04:31  nilspace
*	Created the namespace O_SESSAME.
*	
*	Revision 1.3  2003/04/23 19:16:35  nilspace
*	Removed default argument for AttitudeState::SetState.
*	
*	Revision 1.2  2003/04/23 16:30:58  nilspace
*	Various bugfixes & uploading of all changed code for new programmers.
*	
*	Revision 1.1  2003/04/08 22:51:24  nilspace
*	Initial submission in new directory.
*	
*
******************************************************************************/
