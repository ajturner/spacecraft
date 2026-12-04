//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file Plot.cpp
*  \brief Implementation of the Plot class.
*  \author $Author: rsharo $
*  \version $Revision: 1.4 $
*  \date    $Date: 2003/10/18 21:37:28 $
*//////////////////////////////////////////////////////////////////////////////////////////////////
/* 
*
*/
//////////////////////////////////////////////////////////////////////////////////////////////////

#include "Plot.h"
#include <unistd.h>

namespace O_SESSAME {

bool PlottingAvailable()
{
    static int available = -1;
    if (available < 0)
    {
        if (getenv("OSESSAME_NO_PLOT") != NULL)
            available = 0;
        else
            available = (system("command -v gnuplot > /dev/null 2>&1") == 0) ? 1 : 0;
        if (!available)
            std::cout << "(plotting skipped: gnuplot not found or OSESSAME_NO_PLOT set)" << std::endl;
    }
    return available == 1;
}

std::string WritePlotDataFile(const Matrix &_data)
{
    char name[] = "/tmp/osessame_plot_XXXXXX";
    int fd = mkstemp(name);
    if (fd < 0)
        return std::string();
    close(fd);
    std::ofstream ofile(name);
    ofile << _data;
    ofile.close();
    return std::string(name);
}

Plot::Plot() : m_pipeVar(NULL)
{
    if (PlottingAvailable())
        m_pipeVar = popen("gnuplot", "w");
}

Plot::~Plot()
{
    if (m_pipeVar)
        pclose(m_pipeVar);   // waits for gnuplot to finish before its data files are removed
    for (size_t ii = 0; ii < m_dataFilenames.size(); ++ii)
        remove(m_dataFilenames[ii].c_str());
}

// The 2003 constructors called "Plot();" in their body, which only creates a temporary
// object and left m_pipeVar uninitialized. Delegate to the default constructor instead.
Plot::Plot(const Matrix &_data) : Plot()
{
    AddPlot(_data);
}

Plot::Plot(const Matrix &_data, int _cols[], const int &_numCols) : Plot()
{
    AddPlot(_data, _cols, _numCols);
}

void Plot::AddPlot(const Matrix &_data)
{
    if (!m_pipeVar) return;
    // Write each data set to its own file so later calls do not plot stale data.
    const std::string filename = WritePlotDataFile(_data);
    if (filename.empty()) return;
    m_dataFilenames.push_back(filename);
    fprintf(m_pipeVar, "plot '%s' with linespoints\n", filename.c_str());
    for (int ii = MatrixIndexBase+2; ii < MatrixIndexBase + _data[MatrixColsIndex].getIndexBound(); ++ii)
        fprintf(m_pipeVar, "replot '%s' using 1:%i with linespoints\n", filename.c_str(), ii);
    fflush(m_pipeVar);
}

void Plot::AddPlot(const Matrix &_data, int _cols[], const int &_numCols)
{
    if (!m_pipeVar) return;
    const std::string filename = WritePlotDataFile(_data);
    if (filename.empty()) return;
    m_dataFilenames.push_back(filename);
    for (int ii = 0; ii < _numCols; ++ii)
        fprintf(m_pipeVar, "%s '%s' using 1:%i with linespoints\n",
                (ii == 0 ? "plot" : "replot"), filename.c_str(), _cols[ii]);
    fflush(m_pipeVar);
}

void Plot::Title(const char *_titleString)
{
    if (!m_pipeVar) return;
    fprintf(m_pipeVar, "set title '%s' \n", _titleString);
    fflush(m_pipeVar);
}

void Plot::Set(const char *_parameterName, const char *_values)
{
    if (!m_pipeVar) return;
    fprintf(m_pipeVar, "set %s %s\n", _parameterName, _values);
    fflush(m_pipeVar);
}

void Plot::Command(const char *_stringCommand)
{
    if (!m_pipeVar) return;
    fprintf(m_pipeVar, "%s\n", _stringCommand);
    fflush(m_pipeVar);
}

namespace {
    void WaitForKey()
    {
        std::cout << "Enter a key and press enter to continue..." << std::flush;
        char dummy;
        std::cin >> dummy;
    }
}

void Plot2D(const Matrix &_data)
{
    if (!PlottingAvailable()) return;
    FILE* pipeVar = popen("gnuplot", "w");
    if (!pipeVar) return;
    std::string filename = WritePlotDataFile(_data);
    fprintf(pipeVar, "plot '%s' with linespoints\n", filename.c_str());
    for (int ii = MatrixIndexBase+2; ii < MatrixIndexBase + _data[MatrixColsIndex].getIndexBound(); ++ii)
        fprintf(pipeVar, "replot '%s' using 1:%i with linespoints\n", filename.c_str(), ii);
    fflush(pipeVar);
    WaitForKey();
    pclose(pipeVar);
    remove(filename.c_str());
}

void Plot3D(const Matrix &_data)
{
    if (!PlottingAvailable()) return;
    FILE* pipeVar = popen("gnuplot", "w");
    if (!pipeVar) return;
    std::string filename = WritePlotDataFile(_data);
    fprintf(pipeVar, "splot '%s' with lines\n", filename.c_str());
    fflush(pipeVar);
    WaitForKey();
    pclose(pipeVar);
    remove(filename.c_str());
}

} // close namespace O_SESSAME

// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: Plot.cpp,v $
*	Revision 1.4  2003/10/18 21:37:28  rsharo
*	Removed "../utils" from all qmake project paths. Prepended "utils
*	/" to all #include directives for utils. Removed ".h" extensions from STL header
*	s and referenced STL components from "std::" namespace.  Overall, changed to be
*	more portable.
*	
*	Revision 1.3  2003/05/13 18:58:27  nilspace
*	Cleaned up comments.
*	
*	Revision 1.2  2003/04/27 22:04:34  nilspace
*	Created the namespace O_SESSAME.
*	
*	Revision 1.1  2003/04/08 22:31:25  nilspace
*	Initial Submission.
*	
*	
*
******************************************************************************/
