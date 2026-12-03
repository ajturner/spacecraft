//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file History.cpp
*  \brief Encapsulation of History memento object.
*  \author $Author: nilspace $
*  \version $Revision: 1.10 $
*  \date    $Date: 2003/05/27 17:35:52 $
*//////////////////////////////////////////////////////////////////////////////////////////////////
/*  
*/
//////////////////////////////////////////////////////////////////////////////////////////////////

#include "AttitudeHistory.h"
namespace O_SESSAME {

AttitudeHistory::AttitudeHistory()
{
    ResetHistory();
    m_AttitudeHistory.reserve(HISTORY_RESERVE_SIZE);
    m_AttitudeInterpolations.reserve(HISTORY_RESERVE_SIZE);
}

AttitudeHistory::~AttitudeHistory()
{

}

void AttitudeHistory::AppendHistory(const double &_appendTime, const Rotation &_appendRotation, const Vector &_appendAngVel)
{
    AppendHistory(ssfTime(_appendTime), AttitudeState(_appendRotation, _appendAngVel));
}

void AttitudeHistory::AppendHistory(const ssfTime &_appendTime, const Rotation &_appendRotation, const Vector &_appendAngVel)
{
    History::AppendHistory(_appendTime);
    m_AttitudeHistory.push_back(AttitudeState(_appendRotation, _appendAngVel));
    return;
}
    
void AttitudeHistory::AppendHistory(const double &_appendTime, const AttitudeState &_appendAttitudeState)
{
    AppendHistory(ssfTime(_appendTime), _appendAttitudeState);
}

void AttitudeHistory::AppendHistory(const ssfTime &_appendTime, const AttitudeState &_appendAttitudeState)
{
    History::AppendHistory(_appendTime);
    m_AttitudeHistory.push_back(_appendAttitudeState);
    return;
}

/*! \todo figure out how to append a large chunk of one vector<> to another */
void AttitudeHistory::AppendHistory(const vector<ssfTime> &_appendTime, const vector<AttitudeState> &_appendAttitudeState)
{
    vector<AttitudeState>::const_iterator iter = _appendAttitudeState.begin();
    // History::AppendHistory returns the distance from the end over any overlapping states.
    vector<ssfTime>::difference_type retDistance = History::AppendHistory(_appendTime);
    
    // If there is an overlap, delete the attitude states following the overlap point.
    if(retDistance != 0)
        m_AttitudeHistory.erase(m_AttitudeHistory.end()-retDistance, m_AttitudeHistory.end());

    for(iter = _appendAttitudeState.begin(); iter != _appendAttitudeState.end(); ++iter)
        m_AttitudeHistory.push_back(*iter);

    return;
}

/*! \todo Determine if the multiple AppendHistory's can be combined in some smart way. */
void AttitudeHistory::AppendHistory(const vector<ssfTime> &_appendTime, const vector<Rotation> &_appendRotation, const vector<Vector> &_appendAngVel)
{
    vector<ssfTime>::const_iterator iterTime;
    vector<Rotation>::const_iterator iterRot;
        iterRot = _appendRotation.begin();
    vector<Vector>::const_iterator iterVec;
        iterVec = _appendAngVel.begin();
        
    for(iterTime = _appendTime.begin(); iterTime != _appendTime.end(); ++iterTime)
    {
        AppendHistory(*iterTime, *iterRot, *iterVec);
        ++iterRot;
        ++iterVec;
    }
    return;
}

void AttitudeHistory::ResetHistory()
{
    vector<AttitudeState> newAttitude(0);
    m_AttitudeHistory.swap(newAttitude);
    History::ResetHistory();
    return;
}


Matrix AttitudeHistory::GetHistory(const RotationType &_rotType)
{
    // initialize the output matrix based on the size of the desired output rotation, the angular velocity 
    //	output, and an element for time. The number of rows is equal to the number of time elements.
    int RotVectorSize = (m_AttitudeHistory.back()).GetRotation().GetRotation(_rotType).getIndexBound();
    int AngVelVectorSize = (m_AttitudeHistory.back()).GetAngularVelocity().getIndexBound();
    Matrix returnMatrix(m_TimeHistory.size(), 1 + RotVectorSize + AngVelVectorSize);
    
    for(int ii = 0; ii < m_TimeHistory.size(); ii++)
    {
        returnMatrix(MatrixIndexBase + ii, MatrixIndexBase) = m_TimeHistory[ii].GetSeconds();
        returnMatrix(MatrixIndexBase + ii, _(MatrixIndexBase+1,MatrixIndexBase + RotVectorSize)) = ~m_AttitudeHistory[ii].GetRotation().GetRotation(_rotType);
        returnMatrix(MatrixIndexBase + ii, _(MatrixIndexBase + 1 + RotVectorSize, MatrixIndexBase + RotVectorSize + AngVelVectorSize)) = ~(m_AttitudeHistory[ii].GetAngularVelocity()(_));
    }
    return returnMatrix;
}

AttitudeState AttitudeHistory::GetState(const ssfTime& _requestedTime)
{
    Rotation tempRot;
    Vector tempAngVel(3);
    GetState(_requestedTime, tempRot, tempAngVel);
    return AttitudeState(tempRot, tempAngVel);
}
void AttitudeHistory::GetState(const ssfTime& _requestedTime, Rotation& _returnRotation, Vector& _returnAngVelVector)
{
    // Rewritten in 2026: see OrbitHistory::GetState for the problems in the 2003 version.
    // Check for an empty history before calling back().
    if (m_AttitudeHistory.empty() || !m_OriginalInterpolator)
        return;
    int RotVectorSize = QUATERNION_SIZE;
    int AngVelVectorSize = (m_AttitudeHistory.back()).GetAngularVelocity().getIndexBound();

    vector<ssfTime>::iterator it = std::find(m_TimeHistory.begin(), m_TimeHistory.end(), _requestedTime);
    if (it != m_TimeHistory.end())
    {
        const vector<ssfTime>::difference_type k = std::distance(m_TimeHistory.begin(), it);
        _returnRotation = m_AttitudeHistory[k].GetRotation();
        _returnAngVelVector = m_AttitudeHistory[k].GetAngularVelocity();
        return;
    }

    const int numDataPoints = m_OriginalInterpolator->GetNumberDataPoints();
    const vector<ssfTime>::difference_type start = GetInterpolationWindowStart(_requestedTime, numDataPoints);
    if (start < 0)
    {
        _returnRotation = m_AttitudeHistory.back().GetRotation();
        _returnAngVelVector = m_AttitudeHistory.back().GetAngularVelocity();
        return;
    }

    Vector timeVector(numDataPoints);
    Matrix dataMatrix(numDataPoints, RotVectorSize+AngVelVectorSize);
    for (int ii = 0; ii < numDataPoints; ++ii)
    {
        timeVector(VectorIndexBase + ii) = m_TimeHistory[start + ii].GetSeconds();
        // q and -q are the same attitude. Put every sample in the same hemisphere as the first,
        // otherwise interpolating between q and -q passes through zero and normalizes to NaN.
        Vector q = m_AttitudeHistory[start + ii].GetRotation().GetRotation(Quaternion_Type);
        if (ii > 0)
        {
            double dot = 0.0;
            for (int k = 1; k <= RotVectorSize; ++k) dot += q(k) * dataMatrix(MatrixIndexBase, k);
            if (dot < 0.0) q = -1.0 * q;
        }
        for (int k = 1; k <= RotVectorSize; ++k)
            dataMatrix(MatrixIndexBase + ii, k) = q(k);
        dataMatrix(MatrixIndexBase + ii, _(RotVectorSize+1,RotVectorSize+AngVelVectorSize)) = ~m_AttitudeHistory[start + ii].GetAngularVelocity();
    }
    Interpolator* interpolator = m_OriginalInterpolator->NewPointer();
    interpolator->Interpolate(timeVector, dataMatrix);
    // Copy the values before deleting the interpolator: the returned vector can refer to its storage.
    Vector tempVector(RotVectorSize+AngVelVectorSize);
    tempVector(_) = interpolator->Evaluate(_requestedTime.GetSeconds());
    delete interpolator;

    // Component-wise interpolation of the quaternion; Quaternion::Set renormalizes it.
    // Elements are read one at a time: in the matrix library, the transpose of a sub-vector
    // view ("~v(_(1,4))") released the parent vector's storage when the temporary was destroyed.
    _returnRotation.Set(Quaternion(tempVector(1), tempVector(2), tempVector(3), tempVector(4)));
    if (_returnAngVelVector.getIndexCount() != 3) _returnAngVelVector.initialize(3);
    for (int k = 0; k < 3; ++k)
        _returnAngVelVector(VectorIndexBase + k) = tempVector(RotVectorSize + 1 + k);
    return;
}

} // close namespace O_SESSAME

// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: AttitudeHistory.cpp,v $
*	Revision 1.10  2003/05/27 17:35:52  nilspace
*	Updated to prevent errors.
*	
*	Revision 1.9  2003/05/20 17:50:01  nilspace
*	Updated comments.
*	
*	Revision 1.8  2003/05/13 18:45:35  nilspace
*	Added interpolation functionality.
*	
*	Revision 1.7  2003/05/01 18:24:36  nilspace
*	Prevented overlapping Appends by removing the old states and times.
*	
*	Revision 1.6  2003/04/29 20:57:46  nilspace
*	Updated to work with Propagator.
*	
*	Revision 1.5  2003/04/27 22:04:33  nilspace
*	Created the namespace O_SESSAME.
*	
*	Revision 1.4  2003/04/25 17:14:59  nilspace
*	Added OrbitHistory & made sure it builds.
*	Moved Appending time to History.cpp.
*	
*	Revision 1.3  2003/04/23 17:00:46  nilspace
*	Changed to work with AttitudeState and not Rotation and AngVel seperately.
*	Time is now stored as ssfTime.
*	
*	Revision 1.1  2003/03/27 20:29:19  nilspace
*	Initial Submission.
*
******************************************************************************/
