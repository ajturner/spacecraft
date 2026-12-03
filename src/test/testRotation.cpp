//////////////////////////////////////////////////////////////////////////////////////////////////
/*! \file testRotation.cpp
*  \brief Test program testing & verifying the rotation library.
*  \author $Author: nilspace $
*  \version $Revision: 1.4 $
*  \date    $Date: 2003/08/24 20:59:13 $
*//////////////////////////////////////////////////////////////////////////////////////////////////
/*  
*/
//////////////////////////////////////////////////////////////////////////////////////////////////

#include <iostream>
using namespace std;
#include <iomanip>
using namespace std;
#include "Rotation.h"
#include "Matrix.h"
#include <sstream>

using namespace O_SESSAME;

int main()
{
    Quaternion qInit(0,0,0,1);
    Rotation rotInit(qInit);
    cout << "q - R(q) = " << qInit - rotInit.GetQuaternion() << endl;
    cout << "R(q)->DCM = " << rotInit.GetDCM() << endl;
    Rotation rot2(Quaternion(0.5,0.5,0.5,0.5));
    cout << "R(q(0.5,0.5,0.5,0.5)) = " <<  rot2.GetDCM() << endl;

    Rotation Rot321(Deg2Rad(10),Deg2Rad(0.1),Deg2Rad(-5),321);
    cout << "R(10, 0.1, -5, 321) (degs) = " << Rot321.GetDCM() << endl;
    cout << "R(10, 0.1, -5, 321) (degs) = " << Rot321.GetDCM().GetQuaternion().GetDCM() << endl;


    cout << "R1(-2)" << setprecision(15) << R1(Deg2Rad(-2)) << endl;
    cout << "R2(-5)" << setprecision(15) << R2(Deg2Rad(-5)) << endl;
    cout << "R3(-10)" << setprecision(15) << R3(Deg2Rad(10)) << endl; 
    DirectionCosineMatrix DCM1(Deg2Rad(10),Deg2Rad(0.1),Deg2Rad(-5),321);
    cout << "DCM(10, 0.1, -5, 321) (degs) = " << endl << setprecision(15) << DCM1 << endl;
    Vector xAxis(3);
    xAxis(1) = 1;
    cout << ~xAxis << " -> " << ~(rot2 * xAxis) << endl;
    cout << ~xAxis << " -> " << ~(rotInit * xAxis) << endl;
    
//    ModifiedRodriguezParameters mrp1(Quaternion(0,0.2, -0.3, .2));
    ModifiedRodriguezParameters mrp1(0,0.2, -0.3);
    cout << "mrp1(0,0.2, -0.3): " << ~mrp1;
    cout << "sigmaSq = " << (~mrp1 * mrp1);
    cout << "mrp1->Quat: " << ~mrp1.GetQuaternion();
//    Rotation rot3(mrp1);
    Rotation rot3(mrp1.GetQuaternion());
    cout << "Rot3->Quat->MRP: " << ~rot3.GetQuaternion().GetMRP();
    cout << "Rot3->MRP: " << ~rot3.GetMRP() << endl;
    cout << "Rot3->Quat: " << ~rot3.GetQuaternion();
    cout << "Rot3.DCM->Quaternion: " << ~rot3.GetDCM().GetQuaternion() << endl;
    cout << "mrp1->DCM: " << endl << mrp1.GetDCM() << endl;
    cout << "mrp->Quat->DCM: " << endl << mrp1.GetQuaternion().GetDCM() << endl;
    cout << "Rot3.DCM: " << endl <<  rot3.GetDCM() << endl;
    
    // The 2003 text and binary save/restore demo used ASCIIConverter, BinaryConverter and
    // MatrixConversionForm. Those classes were not included in the SourceForge import, so the
    // demo was removed. The DCM is written to a text stream instead.
    {
        stringstream buffer;
        buffer << rot3.GetDCM();
        cout << "DCM written as text:" << endl << buffer.str() << endl;
    }

    return 0;
}

// Do not change the comments below - they will be added automatically by CVS
/*****************************************************************************
*	$Log: testRotation.cpp,v $
*	Revision 1.4  2003/08/24 20:59:13  nilspace
*	Updated.
*	
*	Revision 1.3  2003/04/27 22:04:34  nilspace
*	Created the namespace O_SESSAME.
*	
*	Revision 1.2  2003/04/23 16:30:59  nilspace
*	Various bugfixes & uploading of all changed code for new programmers.
*	
*	Revision 1.1  2003/03/25 02:26:00  nilspace
*	initial submission of test files.
*
******************************************************************************/
