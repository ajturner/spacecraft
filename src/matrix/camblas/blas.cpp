#include "blas.h"
//
// C++ implementations of level 1 Blas --- selectively replaced by
// other implementations at link time
//
int icopy_(long* n, int* ix, long* incx, int* iy, long* incy)
{
    int* ixp;
    int* iyp;
    long i;
    for(i = 1, ixp = ix, iyp = iy; i <= *n; i++, ixp+=(*incx), iyp+=(*incy))
    *iyp = *ixp;

    return 0;
}
int  lcopy_(long* n, long* ix, long* incx, long* iy, long* incy)
{
    long* ixp;
    long* iyp;
    long i;
    for(i = 1, ixp = ix, iyp = iy; i <= *n;i++, ixp+=(*incx), iyp+=(*incy))
        *iyp = *ixp;
    return 0;
};
int  scopy_(long* n, float* ix, long* incx, float* iy, long* incy)
{
    float* ixp;
    float* iyp;
    long i;
    for(i = 1, ixp = ix, iyp = iy; i <= *n;i++, ixp+=(*incx), iyp+=(*incy))
       *iyp = *ixp;
    return 0;
};



int iscal_(long* n, int* ia, int* ix, long* incx)
{
    int* ixp;
    int a = *ia;
    long i;
    for(i = 1, ixp = ix; i <= *n; i++ , ixp+=(*incx))
    *ixp *= a;
    return 0;
}
int lscal_(long* n, long* la, long* ix, long* incx)
{
    long* ixp;
    long  a = *la;
    long i;
    for(i = 1, ixp = ix; i <= *n; i++ , ixp+=(*incx))
    *ixp *= a;
    return 0;
};
int sscal_(long* n, float* sa, float* ix, long* incx)
{
    float* ixp;
    float a = *sa;
    long i;
    for(i = 1, ixp = ix; i <= *n; i++ , ixp+=(*incx))
    *ixp *= a;
    return 0;
};


int iaxpy_(long* n, int* ia, int* ix, long* incx, int* iy, long* incy)
{
    int* ixp;
    int* iyp;
    int a = *ia;
    long i;
    for(i = 1, ixp = ix, iyp = iy; i  <= *n; i++, ixp+=(*incx), iyp+=(*incy))
    *iyp += a*(*ixp);
    return 0;
}
int laxpy_(long* n, long* la, long* ix, long* incx, long* iy, long* incy)
{
    long* ixp;
    long* iyp;
    long a = *la;
    long i;
    for(i = 1, ixp = ix, iyp = iy; i  <= *n; i++, ixp+=(*incx), iyp+=(*incy))
    *iyp += a*(*ixp);
    return 0;
};
int saxpy_(long* n, float* sa, float* ix, long* incx, float* iy, long* incy)
{
    float* ixp;
    float* iyp;
    float a = *sa;
    long i;
    for(i = 1, ixp = ix, iyp = iy; i  <= *n; i++, ixp+=(*incx), iyp+=(*incy))
        *iyp += a*(*ixp);
    return 0;
};

//
// The following have been replaced by ftc translations of LINPACK
// routines.
//
/*
extern "C" int dscal_(long* n, double* da, double* ix, long* incx)
{
    double* ixp;
    double a = *da;
    long i;
    for(i = 1, ixp = ix; i <= *n; i++ , ixp+=(*incx))
    *ixp *= a;
};
*/

/*
extern "C"  int  dcopy_(long* n, double* ix, long* incx, double* iy, long* incy)
{

    double* ixp;
    double* iyp;
    long i;
    for(i = 1, ixp = ix, iyp = iy; i <= *n; i++, ixp+=(*incx), iyp+=(*incy))
    *iyp = *ixp;

};
*/

/*
extern "C" int daxpy_(long* n, double* da, double* ix, long* incx, double* iy, long* incy)
{
    double* ixp;
    double* iyp;
    double a = *da;
    long i;
    for(i = 1, ixp = ix, iyp = iy; i  <= *n;i++, ixp+=(*incx), iyp+=(*incy))
        *iyp += a*(*ixp);
};
*/


  
