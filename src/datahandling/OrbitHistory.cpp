//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file OrbitHistory.cpp
*  \brief Encapsulation of Orbit History memento object.
*  \author $Author: nilspace $
*  \version $Revision: 1.7 $
*  \date    $Date: 2003/05/22 21:01:31 $
*//////////////////////////////////////////////////////////////////////////////////////////////////
/*  
*/
//////////////////////////////////////////////////////////////////////////////////////////////////

#include "OrbitHistory.h"
namespace O_SESSAME {

OrbitHistory::OrbitHistory()
{
    ResetHistory();
    m_OrbitHistory.reserve(HISTORY_RESERVE_SIZE);
    m_OrbitInterpolations.reserve(HISTORY_RESERVE_SIZE);
}
    
void OrbitHistory::AppendHistory(const double &_appendTime, const OrbitState &_appendOrbitState)
{
    AppendHistory(ssfTime(_appendTime), _appendOrbitState);
}

void OrbitHistory::AppendHistory(const ssfTime &_appendTime, const OrbitState &_appendOrbitState)
{
    History::AppendHistory(_appendTime);
    m_OrbitHistory.push_back(_appendOrbitState);
    return;
}

void OrbitHistory::AppendHistory(const vector<ssfTime> &_appendTime, const vector<OrbitState> &_appendOrbitState)
{
    vector<OrbitState>::const_iterator iter;
    // History::AppendHistory returns the distance from the end over any overlapping states.
    vector<ssfTime>::difference_type retDistance = History::AppendHistory(_appendTime);
    
    // If there is an overlap, delete the orbit states following the overlap point.
    if(retDistance != 0)
        m_OrbitHistory.erase(m_OrbitHistory.end()-retDistance, m_OrbitHistory.end());
        
    // Append the new states to the orbit history.
    for(iter = _appendOrbitState.begin(); iter != _appendOrbitState.end(); ++iter)
        m_OrbitHistory.push_back(*iter);

    return;
}

void OrbitHistory::ResetHistory()
{
    vector<OrbitState> newOrbit(0);
    m_OrbitHistory.swap(newOrbit);
    History::ResetHistory();
    return;
}


Matrix OrbitHistory::GetHistory()
{
    /*! \todo Grab the history depending on the desired state return type (elements, position, velocity, etc.) */
    // initialize the output matrix based on the size of the desired output state, 
    // and an element for time. The number of rows is equal to the number of time elements.
    int OrbitVectorSize = (m_OrbitHistory.back()).GetState().getIndexBound();
    Matrix returnMatrix(m_TimeHistory.size(), 1 + OrbitVectorSize);
    
    for(int ii = 0; ii < m_TimeHistory.size(); ii++)
    {
        returnMatrix(MatrixIndexBase + ii, MatrixIndexBase) = m_TimeHistory[ii].GetSeconds();
        returnMatrix(MatrixIndexBase + ii, _(MatrixIndexBase+1,MatrixIndexBase + OrbitVectorSize)) = ~m_OrbitHistory[ii].GetState();
    }
    return returnMatrix;
}
OrbitState OrbitHistory::GetState(const ssfTime& _requestedTime)
{
    OrbitState tempOrbState;
    GetState(_requestedTime, tempOrbState);
    return tempOrbState;
}
void OrbitHistory::GetState(const ssfTime& _requestedTime, OrbitState& _returnOrbitState)
{
    // The 2003 version indexed the interpolation cache by capacity() instead of size(), read one
    // past the end of the history at the last stored time, and took the interpolation points from
    // the wrong side of the requested time. Interpolations are now built per request.
    if (m_OrbitHistory.empty() || !m_OriginalInterpolator)
        return;

    // Exact match: return the stored state.
    vector<ssfTime>::iterator it = std::find(m_TimeHistory.begin(), m_TimeHistory.end(), _requestedTime);
    if (it != m_TimeHistory.end())
    {
        _returnOrbitState = m_OrbitHistory[std::distance(m_TimeHistory.begin(), it)];
        return;
    }

    const int numDataPoints = m_OriginalInterpolator->GetNumberDataPoints();
    const vector<ssfTime>::difference_type start = GetInterpolationWindowStart(_requestedTime, numDataPoints);
    if (start < 0)
    {   // not enough points to interpolate: return the nearest (only) state
        _returnOrbitState = m_OrbitHistory.back();
        return;
    }

    Vector timeVector(numDataPoints);
    Matrix dataMatrix(numDataPoints, NUM_POSVEL_ELEMENTS);
    for (int ii = 0; ii < numDataPoints; ++ii)
    {
        timeVector(VectorIndexBase + ii) = m_TimeHistory[start + ii].GetSeconds();
        dataMatrix(MatrixIndexBase + ii, _) = ~m_OrbitHistory[start + ii].GetStateRepresentation()->GetPositionVelocity();
    }
    Interpolator* interpolator = m_OriginalInterpolator->NewPointer();
    interpolator->Interpolate(timeVector, dataMatrix);
    // Copy the values before deleting the interpolator: the returned vector can refer to its storage.
    Vector tempVector(NUM_POSVEL_ELEMENTS);
    tempVector(_) = interpolator->Evaluate(_requestedTime.GetSeconds());
    delete interpolator;

    PositionVelocity posVel;
    _returnOrbitState.SetStateRepresentation(&posVel);
    _returnOrbitState.GetStateRepresentation()->SetPositionVelocity(tempVector);
    // Use the same orbit frame as the stored states.
    _returnOrbitState.SetOrbitFrame((m_OrbitHistory.front()).GetOrbitFrame());
}
} // close namespace O_SESSAME

// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: OrbitHistory.cpp,v $
*	Revision 1.7  2003/05/22 21:01:31  nilspace
*	Updated comments and added SetOrbitRepresentation(new PositionVelocity).
*	
*	Revision 1.6  2003/05/20 17:50:01  nilspace
*	Updated comments.
*	
*	Revision 1.5  2003/05/13 18:45:35  nilspace
*	Added interpolation functionality.
*	
*	Revision 1.4  2003/05/01 18:24:36  nilspace
*	Prevented overlapping Appends by removing the old states and times.
*	
*	Revision 1.3  2003/04/27 22:04:33  nilspace
*	Created the namespace O_SESSAME.
*	
*	Revision 1.2  2003/04/25 17:15:00  nilspace
*	Added OrbitHistory & made sure it builds.
*	Moved Appending time to History.cpp.
*	
*	Revision 1.1  2003/04/25 13:39:08  nilspace
*	Initial Submission.
*	
*	Revision 1.1  2003/03/27 20:29:19  nilspace
*	Initial Submission.
*
******************************************************************************/
