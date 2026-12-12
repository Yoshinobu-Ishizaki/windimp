/* 
 * $Id: calc_peak.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <math.h>
#include "specfun.h"
#include "matutil.h"
#include "calc_peak.h"

/* Function prototypes */
void init_matrix(int num, int deg);

#define THRESH 1.0E-10 /* 1.0e-20だったが厳しすぎる */

/* calc_peak */
int deg = 5; /* 4次関数 */
vector v,a,a1,a2;
matrix xx = NULL; 
matrix x1,x2,xi;

/* 
 * 2007.02.08
 * 計算に必要な配列をメモリ割り当てし、必要なのは初期化する
 * プログラム終了時に自動的に開放されるまで保持される。
 * calc_peakの中で毎回x1,x2等のメモリの割り当て開放を行っていたら
 * 計算がnanを返すことがコンパイラによってはあったための対応。
 * ひとつのプログラムにつき、一度しかこの関数が呼ばれないため、
 * 違うサイズの配列計算が必要なときは、バグが出る原因となる。
 * いずれにしろ、カーブフィットの計算部分はチェビシェフ多項式を利用した
 * まったく新しいルーチンかGSLを利用するか変更が必要。
 */
void init_matrix(int num, int deg)
{
    int i, j, k, w;
    double m;

    x1 = new_matrix(num,deg);
    x2 = new_matrix(deg,num);
    xx = new_matrix(deg,deg);
    xi = new_matrix(deg,deg);
    v = new_vector(deg);
    a = new_vector(deg);
    a1 = new_vector(deg-1);
    a2 = new_vector(deg-2);

    w = (num-1) / 2 ;
    /* x1 = (1,x,x^2,x^3,....) */
    for( i = 0; i < num; i++){
	for( j = 0; j < deg; j++){
	    x1[i][j] = wi_powi(-w+i,j);
	}
    }

    /* x2 = Transpose(x1) */
    for( i = 0; i < deg; i++){
	for( j = 0; j < num; j++){
	    x2[i][j] = x1[j][i];
	}
    }

    /* xx = x2.x1 */
    for( i = 0; i < deg;i++){
	for( j = 0; j < deg; j++){
	    m = 0.0;
	    for( k = 0; k < num; k++){
		m += x2[i][k] * x1[k][j];
	    }
	    xx[i][j] = m;
	}
    }

    /* debug 
      matprint(xx,deg,deg,"%.3f ");
      printf("\n");
    */

    /* xx^-1 */
    matinv(deg,xx,xi);
    /* matprint( xi,deg,deg,"%.3f "); */
    return;
}

/* 
 * 4次関数でfit
 */
void calc_peak(vector buf, int num, double* out_x, double* out_y)
{
    int i, k;
    double m, x, fx, fp, xprev, xp, yp, z;

#if 0
    for( i = 0; i < num ; i++){
      printf("%f\n",buf[i]);
    }
    printf("\n");
#endif 

    if( xx == NULL ) init_matrix(num,deg); /* 初期化 */

    /* x2.buf */
    for( i = 0 ; i < deg; i++){
	m = 0.0;
	for( k = 0; k < num; k++){
	    m += x2[i][k] * buf[k];
	}
	v[i] = m;
    }

#if 0
    for( i = 0; i < deg; i++ ){
      printf("%f,",v[i]);
    }
    printf("\n");
#endif
 
    /* フィット関数の係数 */
    for( i = 0; i < deg; i++){
	m = 0.0;
	for( k = 0; k < deg; k++){
	    m += xi[i][k] * v[k];
	}
	a[i] = m;
    }

#if 0 /* debug */
    fprintf(stderr,"fit_function : ");
    for( i = 0; i < deg; i++){
	fprintf(stderr,"%+f ",a[i]);
	if( i != 0 ){
	    if( i == 1 )
		fprintf(stderr,"x ");
	    else
		fprintf(stderr,"x^%d ",i);
	}
    }
    fprintf(stderr,"\n");
#endif

    /* 1階の微係数 */
    for( i = 0; i < deg-1; i++){
	a1[i] = a[i+1] * (i+1);
    }
    
    /* 2階の微係数 */
    for( i = 0; i < deg-2; i++){
	a2[i] = a1[i+1] * (i+1);
    }
    
    /*
     * newton 
     * 初期値xを与えてf'[x]==0の解を求める
     */
    x = 0.0;
    do{
      for( fx=a1[0],i = 1; i < deg-1; i++){
	z = wi_powi(x,i);
#if 0
	printf("pow(%f,%d)=%f\n",x,i,z);
#endif
	fx += a1[i] * z;
      }
      

      for( fp=a2[0],i = 1; i < deg-2; i++){
	    z = wi_powi(x,i);
#if 0
	    printf("pow(%f,%d)=%f\n",x,i,z);
#endif
	    fp += a2[i] * z;
	}

	if( fp == 0 ) fp = 1; /* gouin ni zurasu */
#if 0
	printf("fx=%f,fp=%f\n",fx,fp);
#endif
	xprev = x;
	x -= fx/fp;

    }while( fabs(x-xprev) > THRESH );

    xp = x;
    yp = 0.0;
    for( i = 0; i < deg; i++){
	yp += a[i] * wi_powi(xp,i);
    }

    /* finish */
    *out_x = xp; *out_y = yp;
#if 0
    fprintf(stderr,"kai : x = %f, y = %f\n",xp,yp);
#endif
}




