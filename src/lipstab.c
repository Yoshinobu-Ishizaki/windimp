/*
 * lipstab : linear stability analysis of the blow lip model
 *
 * The lip model of blow (two motions: outward x and shutter y, common
 * mass, springs kx = kL cos A, ky = kL sin A, damping n) is linearized
 * around its static state at the mouth pressure P.  With the input
 * impedance Z (calcimp output, Z*S1) a small oscillation closes the loop
 *
 *     p = Z(w) Y(w,P) p / Cs ,   Y = dU/dp of the lips
 *
 * and it starts (Hopf threshold) when G(w) = Z(w) Y(w,P) / Cs reaches 1:
 * Im G = 0 with Re G >= 1.  For each resonance n of Z (one "partial")
 * only the frequencies between the midpoints to its neighbours are
 * searched, so every partial gets its own threshold Pth_n(flip) and
 * sounding frequency fosc_n(flip) at the threshold, whichever partial
 * wins.  With -r the lip equation and the one-sample delay of blow's
 * time stepping are used instead of the continuous model, so the
 * thresholds match blow at that sample rate.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <complex.h>
#include <getopt.h>

#define RHO 1.14235
#define PI 3.14159265358979323846

static double HLip = 0.005, WLip = 0.01, DLip = 0.003, CDia = 0.02;
static double nLip = 0.01, QLip = 10.0, y0Lip = 0.5E-3, angle = 45.0;
static double fs = 100.0, fp = 1000.0, cstep = 5.0, Pmax = 3000.0;
static double fmax_osc = 2000.0, rate = 0.0, jump = 50.0;

static int nz = 0;
static double *zf;
static double complex *zz;

static const char *message[] = {
    "lipstab [options] <imp file>",
    "",
    "blow の唇モデルを口腔内圧 P のまわりで線形化し、入力インピーダンスと組み合わせて、",
    "共鳴(倍音)ごとに発振の始まる条件を求める。唇共振周波数 flip を -s から -p まで",
    "-c セント刻みで変え、共鳴ごとに 1 行",
    "  flip,n,fres,Pth,fosc,cents,win",
    "を出力する。Pth はその共鳴で発振の始まる口腔内圧(Pa)、fosc はそのときの音の",
    "周波数、cents は fres からのずれ、win はその flip で Pth が最も低い共鳴なら 1。",
    "Pth が -P を越える共鳴は出力しない。",
    "最後に共鳴ごとの要約を # で始まる行で出力する:",
    "  n,fres,Pth_min,flip_at_min,cents_lo,cents_hi,width,sensitivity,win_lo,win_hi",
    "  Pth_min    : 最も低いしきい圧(鳴りやすさ。低いほど鳴らしやすい)",
    "  cents_lo/hi: Pth が -P 以下で、fosc が連続している(1 刻みで -j セント以内)",
    "               範囲の音の高さ(fres からのセント)。width はその幅(音程可動幅)",
    "  sensitivity: その範囲での d(log fosc)/d(log flip)",
    "  win_lo/hi  : そのうち、この共鳴が最も低いしきい圧になる範囲(セント)",
    "",
    "<options>",
    "h : HELP表示",
    "P : 口腔内圧の上限(Pa) default=3000",
    "H,D,W,C,n,Q,A,g : blow と同じ唇のパラメータ(既定値も同じ)",
    "s : 唇共振周波数の開始値(Hz) default=100",
    "p : 唇共振周波数の終了値(Hz) default=1000",
    "c : 唇共振周波数の刻み(セント) default=5",
    "f : 調べる共鳴の上限(Hz) default=2000",
    "j : 連続とみなす fosc の変化の上限(セント/刻み) default=50",
    "r : blow のサンプリング周波数(Hz)。指定すると blow の時間刻みでの",
    "    唇の運動方程式と 1 サンプルの遅れを使う。default=0(連続時間)",
    "",
    "<imp file> : calcimp の出力 (freq,real,imag,...)",
    NULL
};

static void usage(void)
{
    int i;
    for( i = 0; message[i]; i++ ) fprintf(stderr,"%s\n",message[i]);
}

static void read_imp(const char *fname)
{
    FILE *fp_in;
    char buf[1024];
    int cap = 1024;
    double f,re,im;

    if( (fp_in = fopen(fname,"r")) == NULL ){
	fprintf(stderr,"lipstab: cannot open %s\n",fname);
	exit(255);
    }
    zf = malloc(sizeof(double)*cap);
    zz = malloc(sizeof(double complex)*cap);
    while( fgets(buf,sizeof(buf),fp_in) ){
	if( sscanf(buf,"%lf,%lf,%lf",&f,&re,&im) != 3 ) continue;
	if( nz == cap ){
	    cap *= 2;
	    zf = realloc(zf,sizeof(double)*cap);
	    zz = realloc(zz,sizeof(double complex)*cap);
	}
	zf[nz] = f; zz[nz] = re + I*im; nz++;
    }
    fclose(fp_in);
    if( nz < 3 ){
	fprintf(stderr,"lipstab: no impedance data in %s\n",fname);
	exit(255);
    }
}

/* the lip spring-mass-damper, continuous or as stepped by blow */
static double complex lip_den(double k,double m,double w)
{
    if( rate > 0 ){
	double dt = 1.0/rate;
	double complex zi = cexp(-I*w*dt), a = 1.0 - zi;
	return (m*a*a + nLip*dt*a + k*dt*dt)/(dt*dt);
    }
    return k - m*w*w + I*w*nLip;
}

/* lip admittance Y = dU/dp (volume flow per mouthpiece pressure) */
static double complex lip_adm(double w,double P,double flip)
{
    double f2 = 2*PI*flip;
    double mL = nLip*QLip/f2, kL = nLip*QLip*f2;
    double a = angle*PI/180.0, kx = kL*cos(a), ky = kL*sin(a);
    double x0, y0, h0, v0 = sqrt(2*P/RHO);
    double complex Y = 0;

    if( fabs(kx) < 1e-12*kL ) kx = 0;
    if( fabs(ky) < 1e-12*kL ) ky = 0;
    x0 = (kx > 0) ? WLip*HLip*P/kx : 0.0;
    y0 = (ky > 0) ? y0Lip - WLip*DLip*P/ky : 0.0;
    if( y0 < 0 ) y0 = 0;
    h0 = sqrt(x0*x0 + y0*y0);
    if( h0 <= 0 ) return 0;
    /* xi = -W H p / Dx (pushed shut), eta = +W D p / Dy (less suction) */
    if( x0 > 0 )
	Y += WLip*v0*(x0/h0)*(-WLip*HLip/lip_den(kx,mL,w));
    if( y0 > 0 )
	Y += WLip*v0*(y0/h0)*( WLip*DLip/lip_den(ky,mL,w));
    Y -= WLip*h0/(RHO*v0);
    if( rate > 0 ) Y *= cexp(-I*w/rate); /* blow uses p of the last step */
    return Y;
}

/* is the loop unstable at P in the window [i0,i1]?  frequency in *fosc */
static int unstable(double P,double flip,double Cs,int i0,int i1,double *fosc)
{
    int i, found = 0;
    double best = 0, pim = 0, pre = 0;
    double complex g;

    for( i = i0; i <= i1; i++ ){
	g = zz[i]*lip_adm(2*PI*zf[i],P,flip)/Cs;
	if( i > i0 && (pim < 0) != (cimag(g) < 0) ){
	    double t = pim/(pim - cimag(g));
	    double re = pre + t*(creal(g) - pre);
	    if( re >= 1.0 && re > best ){
		best = re;
		*fosc = zf[i-1] + t*(zf[i] - zf[i-1]);
		found = 1;
	    }
	}
	pim = cimag(g); pre = creal(g);
    }
    return found;
}

/* threshold pressure in the window, or -1 when above Pmax */
static double threshold(double flip,double Cs,int i0,int i1,double *fosc)
{
    double P, lo = 0, f;
    for( P = 20.0; P <= Pmax*1.0001; P *= 1.05 ){
	if( unstable(P,flip,Cs,i0,i1,&f) ){
	    double hi = P;
	    int k;
	    if( lo > 0 ){
		for( k = 0; k < 25; k++ ){
		    double mid = 0.5*(lo+hi);
		    if( unstable(mid,flip,Cs,i0,i1,&f) ) hi = mid; else lo = mid;
		}
	    }
	    unstable(hi,flip,Cs,i0,i1,fosc);
	    return hi;
	}
	lo = P;
    }
    return -1;
}

int main(int argc,char *argv[])
{
    int c, i, k, np = 0, *pk, *w0, *w1, nf;
    double Cs, flip, *mag, *fl, **pth, **fos;

    while( (c = getopt(argc,argv,"hP:H:D:W:C:n:Q:A:g:s:p:c:f:j:r:")) != EOF ){
	switch(c){
	case 'h': usage(); exit(0);
	case 'P': Pmax = atof(optarg); break;
	case 'H': HLip = atof(optarg)/1000.0; break;
	case 'D': DLip = atof(optarg)/1000.0; break;
	case 'W': WLip = atof(optarg)/1000.0; break;
	case 'C': CDia = atof(optarg)/1000.0; break;
	case 'n': nLip = atof(optarg); break;
	case 'Q': QLip = atof(optarg); break;
	case 'A': angle = atof(optarg); break;
	case 'g': y0Lip = atof(optarg)/1000.0; break;
	case 's': fs = atof(optarg); break;
	case 'p': fp = atof(optarg); break;
	case 'c': cstep = atof(optarg); break;
	case 'f': fmax_osc = atof(optarg); break;
	case 'j': jump = atof(optarg); break;
	case 'r': rate = atof(optarg); break;
	default: usage(); exit(255);
	}
    }
    if( optind >= argc || fs <= 0 || fp < fs || cstep <= 0 || Pmax <= 20 ){
	usage(); exit(255);
    }
    read_imp(argv[optind]);
    Cs = PI*CDia*CDia/4;

    /* resonances: local maxima of |Z| below fmax_osc */
    mag = malloc(sizeof(double)*nz);
    pk = malloc(sizeof(int)*nz);
    for( i = 0; i < nz; i++ ) mag[i] = cabs(zz[i]);
    for( i = 1; i < nz-1; i++ )
	if( zf[i] <= fmax_osc && mag[i] > mag[i-1] && mag[i] >= mag[i+1] )
	    pk[np++] = i;
    if( np == 0 ){
	fprintf(stderr,"lipstab: no resonance below %g Hz\n",fmax_osc);
	exit(255);
    }
    /* window of each resonance: geometric midpoints to the neighbours */
    w0 = malloc(sizeof(int)*np); w1 = malloc(sizeof(int)*np);
    for( k = 0; k < np; k++ ){
	double flo = (k > 0) ? sqrt(zf[pk[k-1]]*zf[pk[k]]) : zf[pk[k]]/2;
	double fhi = (k < np-1) ? sqrt(zf[pk[k]]*zf[pk[k+1]]) : zf[pk[k]]*1.5;
	for( w0[k] = 1; w0[k] < nz-1 && zf[w0[k]] < flo; w0[k]++ );
	for( w1[k] = w0[k]; w1[k] < nz-1 && zf[w1[k]+1] <= fhi; w1[k]++ );
    }

    nf = (int)floor(1200*log2(fp/fs)/cstep + 1e-9) + 1;
    fl = malloc(sizeof(double)*nf);
    pth = malloc(sizeof(double*)*np); fos = malloc(sizeof(double*)*np);
    for( k = 0; k < np; k++ ){
	pth[k] = malloc(sizeof(double)*nf); fos[k] = malloc(sizeof(double)*nf);
    }
    printf("flip,n,fres,Pth,fosc,cents,win\n");
    for( i = 0; i < nf; i++ ){
	int kw = -1;
	flip = fs*pow(2.0,i*cstep/1200.0);
	fl[i] = flip;
	for( k = 0; k < np; k++ ){
	    pth[k][i] = threshold(flip,Cs,w0[k],w1[k],&fos[k][i]);
	    if( pth[k][i] > 0 && (kw < 0 || pth[k][i] < pth[kw][i]) ) kw = k;
	}
	for( k = 0; k < np; k++ ){
	    if( pth[k][i] <= 0 ) continue;
	    printf("%.3f,%d,%.3f,%.1f,%.3f,%.1f,%d\n",flip,k+1,zf[pk[k]],
		   pth[k][i],fos[k][i],1200*log2(fos[k][i]/zf[pk[k]]),k == kw);
	}
	for( k = 0; k < np; k++ ) /* remember the winner in the sign */
	    if( k != kw && pth[k][i] > 0 ) pth[k][i] = -pth[k][i] - 1;
    }

    /* summary per resonance */
    printf("# n,fres,Pth_min,flip_at_min,cents_lo,cents_hi,width,sensitivity,win_lo,win_hi\n");
    for( k = 0; k < np; k++ ){
	int imin = -1, a, b, j, cnt = 0;
	double fres = zf[pk[k]], lo, hi, wlo = 1e30, whi = -1e30;
	double sx = 0, sy = 0, sxx = 0, sxy = 0, sens;
#define PTH(k,i) (pth[k][i] > 0 ? pth[k][i] : (pth[k][i] < -1 ? -pth[k][i]-1 : -1))
	for( i = 0; i < nf; i++ )
	    if( PTH(k,i) > 0 && (imin < 0 || PTH(k,i) < PTH(k,imin)) ) imin = i;
	if( imin < 0 ) continue;
	/* contiguous run around the minimum without jumps of fosc */
	for( a = imin; a > 0 && PTH(k,a-1) > 0
		 && fabs(1200*log2(fos[k][a-1]/fos[k][a])) <= jump; a-- );
	for( b = imin; b < nf-1 && PTH(k,b+1) > 0
		 && fabs(1200*log2(fos[k][b+1]/fos[k][b])) <= jump; b++ );
	lo = 1e30; hi = -1e30;
	for( j = a; j <= b; j++ ){
	    double ce = 1200*log2(fos[k][j]/fres), x = log(fl[j]), y = log(fos[k][j]);
	    if( ce < lo ) lo = ce;
	    if( ce > hi ) hi = ce;
	    if( pth[k][j] > 0 ){
		if( ce < wlo ) wlo = ce;
		if( ce > whi ) whi = ce;
	    }
	    sx += x; sy += y; sxx += x*x; sxy += x*y; cnt++;
	}
	sens = (cnt > 1 && cnt*sxx - sx*sx > 0) ? (cnt*sxy - sx*sy)/(cnt*sxx - sx*sx) : 0;
	if( wlo > whi )
	    printf("# %d,%.3f,%.1f,%.3f,%.1f,%.1f,%.1f,%.3f,,\n",k+1,fres,
		   PTH(k,imin),fl[imin],lo,hi,hi-lo,sens);
	else
	    printf("# %d,%.3f,%.1f,%.3f,%.1f,%.1f,%.1f,%.3f,%.1f,%.1f\n",k+1,fres,
		   PTH(k,imin),fl[imin],lo,hi,hi-lo,sens,wlo,whi);
    }
    return 0;
}
