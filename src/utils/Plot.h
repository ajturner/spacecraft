//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file Plot.h
*  \brief Interface to GNUPLOT (http://www.gnuplot.org)
*  \author $Author: rsharo $
*  \version $Revision: 1.6 $
*  \date    $Date: 2003/10/18 21:37:28 $
*//////////////////////////////////////////////////////////////////////////////////////////////////
/* 
* \todo figure out if this can be done w/ 1 instance of gnuplot
*/
//////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef __PLOT_H__
#define __PLOT_H__

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "Matrix.h"

namespace O_SESSAME {

/*! \brief Return true if plots should be drawn: gnuplot is on the PATH and the
 *  environment variable OSESSAME_NO_PLOT is not set. The result is cached. */
bool PlottingAvailable();

/*! \brief Write a matrix to a new temporary data file and return its name ("" on failure). */
std::string WritePlotDataFile(const Matrix &_data);

/*! \brief Simple interface to gnuplot through a pipe.
* \ingroup Utilities
*
* If gnuplot is not installed (or OSESSAME_NO_PLOT is set) every call is a no-op, so the
* examples and tests run unattended.
*/
class Plot
{
public:
    Plot();
    virtual ~Plot();
    Plot(const Matrix &_data);
    Plot(const Matrix &_data, int _cols[], const int &_numCols);
    /*! \brief Plot all columns of _data against column 1. */
    void AddPlot(const Matrix &_data);
    /*! \brief Plot the listed columns (1-based) of _data against column 1. */
    void AddPlot(const Matrix &_data, int _cols[], const int &_numCols);
    void Title(const char *_titleString);
    void Set(const char *_parameterName, const char *_values);
    void Command(const char *_stringCommand);
private:
    Plot(const Plot&);            // not copyable: owns a pipe
    Plot& operator=(const Plot&);
    FILE* m_pipeVar;
    std::vector<std::string> m_dataFilenames;   // one file per AddPlot call, removed in the destructor
};

/*! \brief Plot all columns of a matrix against its first column (2D). Waits for a key press if a plot was shown. */
void Plot2D(const Matrix &_data);

/*! \brief Plot the first three columns of a matrix as a 3D curve. Waits for a key press if a plot was shown. */
void Plot3D(const Matrix &_data);

} // close namespace O_SESSAME

#endif

// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: Plot.h,v $
*	Revision 1.6  2003/10/18 21:37:28  rsharo
*	Removed "../utils" from all qmake project paths. Prepended "utils
*	/" to all #include directives for utils. Removed ".h" extensions from STL header
*	s and referenced STL components from "std::" namespace.  Overall, changed to be
*	more portable.
*	
*	Revision 1.5  2003/05/13 18:58:27  nilspace
*	Cleaned up comments.
*	
*	Revision 1.4  2003/05/01 20:28:19  nilspace
*	Added stdio.h to includes.
*	
*	Revision 1.3  2003/04/27 22:04:34  nilspace
*	Created the namespace O_SESSAME.
*	
*	Revision 1.2  2003/04/23 16:28:38  nilspace
*	Added functionality to general plot functions.
*	
*	Revision 1.1  2003/04/08 22:31:25  nilspace
*	Initial Submission.
*	
*	
*
******************************************************************************/
