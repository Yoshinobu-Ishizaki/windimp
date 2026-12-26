/*
 * $Id: blow.c 3 2013-08-03 07:37:16Z yoshinobu $
 * 与えられたインパルスレスポンスファイルを使って、計算で吹鳴データを
 * 作成し、WAV ファイルに書き出すプログラム
 */

#include "kutils.h"
#include "sound.h"
#include <limits.h>
#include <getopt.h>
#include <string.h>
#include <math.h>

/* #define LOGGING */ /* writes a large log of every time step */

extern int optind;
extern char* optarg;

#ifndef lint
static char vcid[] = "$Id: blow.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

/* globals */
#define DSIZE 4096
#define RHO 1.14235 /* density of air (36.0deg) */
char outname[256]; /* output file name */
double Pb = 2000.0;
double HLip = 0.005;
double WLip = 0.01;
double DLip = 0.003;
double CDia = 0.02;
double nLip = 0.01;
double QLip = 10.0;
double ts = 0.2;
double fs = 440.0;
double fp = 0.0; /* 0: same as fs (a fixed lip) */
double scalefactor = 1.0;
double sprng_angle = 45.0;
double xmax = 0.0; /* 0.8E-3; */
double ymax = 0.0; /* 0.15E-3; */
double gLip = 0.5E-3; /* rest opening of the lip (-g), split by the spring
			 angle: g cos A front-back, g sin A vertical */
double attack_time = 0.0;
double dt = 0.0; /* jikan kizami */
unsigned long max_count,conv_num = 0; /* 0: the whole impulse response */
double duffing = 0.0; /* これ以下だと振動が無くなる */
double target_freq = 0.0; /* -F: search lip parameters for this frequency */
double target_tol = 30.0; /* -T: accepted deviation in cents */
int angle_set = 0, gap_set = 0; /* -A / -g given: keep them in the search */
/* -K: mouth pressure schedule (t,P rows, linear between them) */
int nsched = 0;
double *sched_t = NULL, *sched_P = NULL;
/* -L: hold the sounding frequency by adjusting the lip frequency */
double lock_freq = 0.0;
char lock_log[256] = "";
char lock_par = 's'; /* -j: the parameter -L corrects */
double window_f0( const double* x, unsigned long start, unsigned long n,
		  double target, double* rms );
double Pramp = 0.0; /* -R: mouth pressure at the middle of a triangular sweep */
char* map_pressures = NULL; /* -M: list of mouth pressures for the map */
double map_step = 10.0; /* -c: lip frequency step of the map (cents) */
int quiet = 0; /* no progress messages (during the search) */

static char* message[] = {
    "blow : usage",
    " blow -[hvo:S:P:H:D:W:C:n:Q:t:s:p:TA:] <impulse resp>",
    "与えられたインパルスレスポンスファイルを使って、",
    "計算で吹鳴データを作成し、WAV ファイルに書き出すプログラム。",
    "基本的には入力ファイルの拡張子を.wavに置き換えたファイルが作成される。",
    "音データ振幅の限界は呼気圧に等しくなるように取ってあるが",
    "低い音では限界を越える場合がある。",
    "その場合は-Sを指定することでS倍の限界値を設定することが出来る。",
    "",
    "<options>",
    "h : HELP表示",
    "v : VERSION表示",
    "o : デフォルトの代わりに出力ファイル名を指定する",
    "",
    "P : 呼気圧(Pa) default=2kPa",
    "H : 唇受圧高(mm) default=5mm",
    "D : 唇受圧厚(mm) default=3mm",
    "W : 唇受圧幅(mm) default=10mm",
    "C : カップ直径(mm) default=20mm",
    "n : 唇粘性(Ns/m) default=0.01",
    "Q : 唇Q値 default=10.0",
    "x : アパチュア開口最大x値(この値を越えることを許さない) default=0mm",
    "y : アパチュア開口最大y値(この値を越えることを許さない) default=0mm",
    "    x,yは0を指定すると制限無しとする",
    "Y : 唇はダッフィング振動子と考えそのバネ定数が2倍になる変移を指定(mm)",
    "    default=0mm。0を指定すると線形バネとして扱う。0.8mmぐらいが推奨",
    "t : 計算する時間間隔(s) default=0.2sec",
    "s : 唇共振周波数の初期値(Hz) default=440Hz",
    "p : 唇共振周波数の終了値(Hz) default=-s と同じ(唇の周波数は一定)",
    "a : アタック時間を指定(s)(この間に0->Pまで呼気圧が増大する)default=0.0",
    "S : 出力振幅の限界値の係数(限界=PxS Pa)",
    "A : 唇バネの角度を指定する。0°なら前後方向,90°なら垂直方向のバネとなる",
    "    (default 45°は等方的唇を仮定していることにもなる。)",
    "N : p=g*u畳み込み積分の点数を指定する default=0 (インパルス応答の全長)",
    "g : 唇の静止時の開き(mm) default=0.5mm。-A の角度で前後 g*cosA と",
    "    上下 g*sinA に分け、それぞれのばねがその開きに引き戻す",
    "    (-A 0 なら前後だけ、-A 90 なら上下だけ)。",
    "    上下方向は アパチュア内の圧力(噴流のベルヌーイ圧 = p)と口腔の P の差",
    "    -W*D*(P-p) で閉じる向きに押される。",
    "F : 目標の発振周波数(Hz)。-A,-g,-s の候補で短い試し吹きをして、",
    "    この周波数に最も近く鳴る唇のパラメータを選んでから音を作る",
    "    (-A,-g を指定するとその値に固定して探す。-s,-p は無視される)。",
    "    -T 以内で鳴る組み合わせが無ければ、最も近い結果を表示して終了コード 1 で終わる",
    "T : -F で許すずれ(セント) default=30",
    "K : 口腔内圧の時間変化のファイル(各行 t,P。行の間は直線、最後の行の後は一定)。",
    "    -P、-R、-a より優先する",
    "L : 音の高さを L(Hz)に保つ。20 ms ごとに直近 40 ms の音の高さを測り、唇の共振周波数",
    "    (-s が初期値)を直す(1 回に 2 % まで)。測った音の高さが L から 150 セント以上",
    "    離れている(別の倍音)か鳴っていないときは直さない。負の値なら直さずに -l の記録だけ書く",
    "j : -L で直すパラメータ: s(唇の共振周波数、既定)、g、Q、H",
    "l : -L の記録を書くファイル(各行 t,P,flip,f,cents,prms,par。par は -j のパラメータの値)",
    "R : 口腔内圧を -P から R(Pa)まで直線的に上げ、また -P まで下げる(-t の前半と",
    "    後半)。クレッシェンドとデクレッシェンドの計算に使う(-a は無視される)",
    "M : 吹奏マップ。カンマ区切りの口腔内圧(Pa)ごとに、唇共振周波数を -s から -p まで",
    "    -c セント刻みで変えて -t 秒ずつ計算し、音声ファイルの代わりに表を標準出力に書く:",
    "      P,flip,f,n,cents,prms,gain",
    "    f は定常に鳴った音の周波数(鳴らない・定常でなければ空)、n はインパルス応答から",
    "    求めた何番目の共鳴に近いか、cents はその共鳴からのずれ、prms は後半の音圧の",
    "    実効値(Pa)、gain = prms/P(鳴りやすさ)。最後に # で始まる行で、圧力と共鳴ごとの",
    "    要約 P,n,fres,count,lip_width,cents_lo,cents_hi,width,gain_max,gain_mean を書く",
    "    (count: 鳴った唇周波数の数、lip_width: その幅(セント、発音可能範囲)、",
    "    cents_lo/hi, width: 唇周波数が連続する最も長い区間で鳴った音の高さの範囲)",
    "c : -M での唇共振周波数の刻み(セント) default=10",
    "",
    "<impulse resp> : imp2implsで作成されたインパルス応答データ",
    "  このデータの時間刻みが計算の時間刻みとして使われる",
    NULL
};

static void read_sched( const char* fname )
{
    FILE* fp_s = fopen(fname,"r");
    char buf[256];
    double t, P;
    int cap = 0;
    if( fp_s == NULL ){
	fprintf(stderr,"cant open %s\n",fname);
	exit(255);
    }
    while( fgets(buf,sizeof(buf),fp_s) ){
	if( sscanf(buf,"%lf,%lf",&t,&P) != 2 ) continue;
	if( nsched == cap ){
	    cap = cap ? 2*cap : 64;
	    sched_t = realloc(sched_t,sizeof(double)*cap);
	    sched_P = realloc(sched_P,sizeof(double)*cap);
	}
	sched_t[nsched] = t; sched_P[nsched] = P; nsched++;
    }
    fclose(fp_s);
    if( nsched == 0 ){
	fprintf(stderr,"no t,P rows in %s\n",fname);
	exit(255);
    }
}

static double sched_at( double t )
{
    int k;
    if( t <= sched_t[0] ) return sched_P[0];
    for( k = 1; k < nsched; k++ )
	if( t <= sched_t[k] )
	    return sched_P[k-1] + (sched_P[k] - sched_P[k-1])
		*(t - sched_t[k-1])/(sched_t[k] - sched_t[k-1]);
    return sched_P[nsched-1];
}

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,
			"hvo:S:P:H:D:W:C:n:Q:x:y:Y:t:s:p:a:A:N:g:F:T:M:c:R:K:L:l:j:")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    exit(0);
	    break;
	case 'v':
	    fprintf(stderr,"blow %s\n",vcid);
	    exit(0);
	    break;
	case 'o':
	    strcpy(outname,optarg);
	    break;
	case 'S':
	    scalefactor = atof(optarg);
	    break;
	case 'P':
	    Pb = atof(optarg);
	    break;
	case 'H':
	    HLip = atof(optarg) / 1000.0;
	    break;
	case 'W':
	    WLip = atof(optarg) / 1000.0;
	    break;
	case 'D':
	    DLip = atof(optarg) / 1000.0;
	    break;
	case 'C':
	    CDia = atof(optarg) / 1000.0;
	    break;
	case 'n':
	    nLip = atof(optarg);
	    break;
	case 'Q':
	    QLip = atof(optarg);
	    break;
	case 'x':
	    xmax = atof(optarg)*0.001;
	    break;
	case 'y':
	    ymax = atof(optarg)*0.001;
	    break;
	case 'Y':
	    duffing = atof(optarg)*0.001;
	    break;
	case 'g':
	    gLip = atof(optarg)*0.001;
	    gap_set = 1;
	    break;
	case 'F':
	    target_freq = atof(optarg);
	    break;
	case 'T':
	    target_tol = atof(optarg);
	    break;
	case 't':
	    ts = atof(optarg);
	    break;
	case 's':
	    fs = atof(optarg);
	    break;
	case 'p':
	    fp = atof(optarg);
	    break;
	case 'a':
	    attack_time = atof(optarg);
	    break;
	case 'A':
	    sprng_angle = atof(optarg);
	    angle_set = 1;
	    break;
	case 'N':
	    conv_num = atol(optarg);
	    break;
	case 'M':
	    map_pressures = optarg;
	    break;
	case 'c':
	    map_step = atof(optarg);
	    break;
	case 'R':
	    Pramp = atof(optarg);
	    break;
	case 'K':
	    read_sched(optarg);
	    break;
	case 'L':
	    lock_freq = atof(optarg);
	    break;
	case 'j':
	    lock_par = optarg[0];
	    if( strchr("sgQH",lock_par) == NULL ){
		fprintf(stderr,"-j takes s, g, Q or H\n");
		exit(255);
	    }
	    break;
	case 'l':
	    strncpy(lock_log,optarg,sizeof(lock_log)-1);
	    break;
	}
    }
}

/*
 * read impulse response data 
 */
double* read_ires(FILE *in,double* delta, unsigned long *num)
{
    char str[MAX_LINE_BUF],*s;
    double *buf,x,y;
    unsigned long count,i=0;

    buf = malloc( sizeof(double) * DSIZE );
    if( buf == NULL ){
	fprintf(stderr,"cant allocate memory\n");
	exit(255);
    }
    count = DSIZE;

    fgetstr(str,MAX_LINE_BUF,in); /* skip first line */
    while( fgetstr(str,MAX_LINE_BUF,in) != NULL ){
	s = strtok(str,",");
	if( s != NULL ){
	    x = atof(s);
	    s = strtok(NULL,",");
	    y = ( s != NULL ) ? atof(s) : 0.0; /* line without a comma */
	}
	buf[i] = y;
	if( i == 1 )
	    *delta = x;

	i++;

	if( i == count ){
	    count += DSIZE;
	    buf = realloc( buf, sizeof(double) * count );
	    if( buf == NULL ){
		fprintf(stderr,"memory full\n");
		exit(255);
	    }
	}
    }

    *num = i;
    return buf;
}

/*
 * Fast convolution p[i] = sum_j h[j] u[i-j] computed sample by sample
 * (u[i] is known only after p[i-1]): the first PC_B taps directly, the
 * rest by uniformly partitioned overlap-save FFT convolution, whose blocks
 * use only input blocks that are already complete.  About 30 times faster
 * than the direct sum for an impulse response of 0.4 s at 44100 Hz.
 */
#define PC_B 128            /* block length */
#define PC_N (2*PC_B)       /* FFT length */

typedef struct {
    const double *h;
    unsigned long n;        /* taps */
    int nb;                 /* tail blocks (h[PC_B*k ...], k = 1..nb) */
    double *Hr, *Hi;        /* spectra of the tail blocks, nb*PC_N */
    double *Xr, *Xi;        /* ring of input spectra, nb*PC_N */
    int xpos;               /* ring index of the newest input spectrum */
    unsigned long nx;       /* input spectra made so far */
    double tail[PC_B];      /* tail part of the current output block */
    double cosw[PC_N/2], sinw[PC_N/2];
} pconv;

static void pc_fft( const pconv* c, double* re, double* im, int inverse )
{
    int i, j, k, len;
    for( i = 1, j = 0; i < PC_N; i++ ){ /* bit reversal */
	int bit = PC_N >> 1;
	for( ; j & bit; bit >>= 1 ) j ^= bit;
	j ^= bit;
	if( i < j ){
	    double t = re[i]; re[i] = re[j]; re[j] = t;
	    t = im[i]; im[i] = im[j]; im[j] = t;
	}
    }
    for( len = 2; len <= PC_N; len <<= 1 ){
	int step = PC_N/len;
	for( i = 0; i < PC_N; i += len ){
	    for( k = 0; k < len/2; k++ ){
		double wr = c->cosw[k*step], wi = inverse ? c->sinw[k*step] : -c->sinw[k*step];
		int a = i + k, b = i + k + len/2;
		double tr = re[b]*wr - im[b]*wi, ti = re[b]*wi + im[b]*wr;
		re[b] = re[a] - tr; im[b] = im[a] - ti;
		re[a] += tr; im[a] += ti;
	    }
	}
    }
}

static void pc_init( pconv* c, const double* h, unsigned long n )
{
    int k, i;
    memset(c,0,sizeof(*c));
    c->h = h; c->n = n;
    for( i = 0; i < PC_N/2; i++ ){
	c->cosw[i] = cos(PI2*i/PC_N); c->sinw[i] = sin(PI2*i/PC_N);
    }
    c->nb = ( n > PC_B ) ? (int)((n - PC_B + PC_B - 1)/PC_B) : 0;
    if( c->nb == 0 ) return;
    c->Hr = calloc((size_t)c->nb*PC_N,sizeof(double));
    c->Hi = calloc((size_t)c->nb*PC_N,sizeof(double));
    c->Xr = calloc((size_t)c->nb*PC_N,sizeof(double));
    c->Xi = calloc((size_t)c->nb*PC_N,sizeof(double));
    for( k = 0; k < c->nb; k++ ){
	double *r = c->Hr + (size_t)k*PC_N, *im = c->Hi + (size_t)k*PC_N;
	for( i = 0; i < PC_B; i++ ){
	    unsigned long j = (unsigned long)(k+1)*PC_B + i;
	    r[i] = ( j < n ) ? h[j] : 0.0;
	}
	pc_fft(c,r,im,0);
    }
    c->xpos = -1;
}

static void pc_free( pconv* c )
{
    free(c->Hr); free(c->Hi); free(c->Xr); free(c->Xi);
}

/* p[i] for the input u[0..i] (u[i] already stored) */
static double pc_step( pconv* c, const double* u, unsigned long i )
{
    unsigned long r = i % PC_B, j, mm;
    double p = 0.0;
    int k;

    if( c->nb > 0 && r == 0 ){
	/* tail of output block m = i/PC_B: sum_k H_k X_{m-k}, k = 1..nb */
	double Yr[PC_N], Yi[PC_N];
	memset(Yr,0,sizeof(Yr)); memset(Yi,0,sizeof(Yi));
	for( k = 1; k <= c->nb && (unsigned long)k <= c->nx; k++ ){
	    int q = ((c->xpos - (k-1)) % c->nb + c->nb) % c->nb;
	    const double *hr = c->Hr + (size_t)(k-1)*PC_N, *hi = c->Hi + (size_t)(k-1)*PC_N;
	    const double *xr = c->Xr + (size_t)q*PC_N, *xi = c->Xi + (size_t)q*PC_N;
	    int f;
	    for( f = 0; f < PC_N; f++ ){
		Yr[f] += hr[f]*xr[f] - hi[f]*xi[f];
		Yi[f] += hr[f]*xi[f] + hi[f]*xr[f];
	    }
	}
	pc_fft(c,Yr,Yi,1);
	for( j = 0; j < PC_B; j++ ) c->tail[j] = Yr[PC_B + j]/PC_N;
    }
    mm = MIN(i+1, MIN(c->n, PC_B));
    for( j = 0; j < mm; j++ ) p += c->h[j]*u[i-j];
    if( c->nb > 0 ){
	p += c->tail[r];
	if( r == PC_B-1 ){ /* input block complete: X = FFT([prev, this]) */
	    double *xr, *xi;
	    unsigned long b0 = i + 1 - PC_B;
	    c->xpos = (c->xpos + 1) % c->nb;
	    xr = c->Xr + (size_t)c->xpos*PC_N; xi = c->Xi + (size_t)c->xpos*PC_N;
	    for( j = 0; j < PC_B; j++ ){
		xr[j] = ( b0 >= PC_B ) ? u[b0 - PC_B + j] : 0.0;
		xr[PC_B + j] = u[b0 + j];
	    }
	    memset(xi,0,PC_N*sizeof(double));
	    pc_fft(c,xr,xi,0);
	    c->nx++;
	}
    }
    return p;
}

/*
 * calculate blew sound 
 */
double* calc_blow(double *ires ,unsigned long nires)
{
    unsigned long i,rate,done=0;
    double *pl,*ul;
    double x,y,p,u,x1,x2,y1,y2,mL,kL,f,Cs,T,kx,ky,sa,Tx,Ty,now,xr,yr;
    double P;
    pconv pc;
    unsigned long lock_ctl = 0, lock_win = 0;
    FILE* lockfp = NULL;

#ifdef LOGGING
    FILE* logfile;
    logfile = fopen("blow.log","w");
    fprintf(logfile,"tm,x,y,u,p\n");
#endif

    max_count = ts/dt;
    pl = malloc( sizeof(double) * max_count );
    ul = malloc( sizeof(double) * max_count );
    pc_init(&pc,ires,nires);
    if( pl == NULL || ul == NULL ){
	fprintf(stderr,"cant assign memory\n");
	exit(255);
    }

    now = 0.0;
    f = fs;
    mL = nLip*QLip/PI2/f;
    kL = nLip*QLip*PI2*f;
    sa = sprng_angle * PI/180.0;
    kx = kL * cos(sa);
    ky = kL * sin(sa); 
    T = mL + nLip*dt + kL*dt*dt;
    Tx = mL + nLip*dt + kx*dt*dt;
    Ty = mL + nLip*dt + ky*dt*dt;
    Cs = PI*CDia*CDia/4;
    if( lock_freq != 0 ){
	lock_ctl = (unsigned long)(0.02/dt + 0.5);
	lock_win = (unsigned long)(0.04/dt + 0.5);
	if( strlen(lock_log) > 0 ){
	    lockfp = fopen(lock_log,"w");
	    if( lockfp == NULL ){
		fprintf(stderr,"cant open %s\n",lock_log);
		exit(255);
	    }
	    fprintf(lockfp,"t,P,flip,f,cents,prms,par\n");
	}
    }

    for(i = 0 ; i < max_count ; i++){
	if( i == 0 ){
	    /* both motions start at their rest openings */
	    x1 = x2 = gLip*cos(sa);
	    y1 = y2 = gLip*sin(sa);
	    p = 0.0;
	}else{
	    x2 = x1;
	    y2 = y1;
	    x1 = x;
	    y1 = y;
	    p = pl[i-1];
	}
	
	now = (double)i * dt;
	if( now < attack_time )
	    P = Pb*now/attack_time;
	else
	    P = Pb;
	if( nsched > 0 )
	    P = sched_at(now);
	else if( Pramp > 0 ){ /* -R: Pb -> Pramp -> Pb, linear, over ts */
	    double half = ts/2;
	    P = ( now < half ) ? Pb + (Pramp - Pb)*now/half
		: Pramp + (Pb - Pramp)*(now - half)/half;
	}

	/* LOOP */
	/* -L: like a player listening, correct the lip toward the pitch */
	if( lock_freq != 0 && i >= lock_win && i % lock_ctl == 0 ){
	    double lf = fabs(lock_freq), rms, f0 = window_f0(pl, i - lock_win, i, lf, &rms);
	    double c = ( f0 > 0 ) ? 1200*log2(f0/lf) : 0.0;
	    if( lock_freq > 0 && f0 > 0 && fabs(c) < 150 ){
		/* a step against the error, from the rough sensitivity of the
		   pitch to each parameter, limited per correction */
		double d;
		switch( lock_par ){
		case 'g': /* a wider rest opening lowers the pitch (~ -250 cents/mm) */
		    d = c/300.0; if( d > 0.02 ) d = 0.02; if( d < -0.02 ) d = -0.02;
		    gLip += d*0.001;
		    if( gLip < 0 ) gLip = 0;
		    break;
		case 'Q': /* a higher Q lowers the pitch (~ -30 cents per unit) */
		    d = c/40.0; if( d > 0.2 ) d = 0.2; if( d < -0.2 ) d = -0.2;
		    QLip += d;
		    if( QLip < 0.5 ) QLip = 0.5;
		    break;
		case 'H': /* a taller lip raises the pitch (~ +25 cents/mm) */
		    d = -c/30.0; if( d > 0.05 ) d = 0.05; if( d < -0.05 ) d = -0.05;
		    HLip += d*0.001;
		    if( HLip < 0.0002 ) HLip = 0.0002;
		    break;
		default: { /* the lip frequency */
		    double k = lf/f0;
		    if( k > 1.02 ) k = 1.02;
		    if( k < 0.98 ) k = 0.98;
		    f *= k;
		}
		}
		mL = nLip*QLip/PI2/f;
		kL = nLip*QLip*PI2*f;
	    }
	    if( lockfp )
		fprintf(lockfp,"%.3f,%.1f,%.3f,%.3f,%.2f,%.2f,%.4f\n",now,P,f,f0,
			f0 > 0 ? c : 0.0,rms,
			lock_par == 'g' ? gLip*1000 : lock_par == 'Q' ? QLip
			: lock_par == 'H' ? HLip*1000 : f);
	}
	if( fs != fp && lock_freq <= 0 ){ /* also with -L negative */
	    f = fs + (fp-fs)*now/ts;
	    mL = nLip*QLip/PI2/f;
	    kL = nLip*QLip*PI2*f;
	}
	if( duffing != 0.0 ){
	    /* duffing oscillator */
	    kx = kL * cos(sa) * (1+(x*x+y*y)/pow(duffing,2));
	    ky = kL * sin(sa) * (1+(x*x+y*y)/pow(duffing,2)); 
	}else{
	    kx = kL * cos(sa);
	    ky = kL * sin(sa);
	}

	Tx = mL + nLip*dt + kx*dt*dt;
	Ty = mL + nLip*dt + ky*dt*dt;
	/* rest opening -g split by the spring angle (-L -j g may change it) */
	xr = gLip*cos(sa);
	yr = gLip*sin(sa);

#if 1
	/* 2-dimensional model */
	/* the outward spring pulls back to the rest opening xr */
	x = ( WLip*HLip*dt*dt*(P-p) + kx*dt*dt*xr
	      + (2*mL+nLip*dt)*x1 - mL*x2 )/Tx;
	/* vertical (shutter) motion: the jet through the aperture has the
	   Bernoulli pressure P - rho v^2/2 = p (the jet separates at the
	   exit), the mouth side of the lip has P, so the net force
	   -W*D*(P-p) closes the lips when the pressure difference (and the
	   speed of the jet) grows.  The spring pulls back to the rest
	   opening yr.  (Up to 1.4.0 the force was +W*D*p around 0.) */
	y = ( -WLip*DLip*dt*dt*(P-p) + ky*dt*dt*yr
	      + (2*mL+nLip*dt)*y1 - mL*y2 )/Ty;
	
	/* if( x < 0 && y < 0 ) 
	   x = y = 0.0; */
	/* Lip collision */
	if( x < 0 )
	    x = 0.0;
	if( xmax != 0 && x > xmax )
	    x = xmax;
	if( y < 0 )
	    y = 0.0;
	if( ymax != 0 && y > ymax )
	    y = ymax;
	/* a direction without a spring does not move (-A 0: outward only,
	   -A 90: shutter only), as in lipstab; without a spring it would
	   open freely whenever p > P */
	if( fabs(kx) <= 1e-12*kL )
	    x = 0.0;
	if( fabs(ky) <= 1e-12*kL )
	    y = 0.0;

	u = WLip/Cs*sqrt( 2/RHO*(x*x+y*y)*fabs(P-p) );
	if( P < p )
	    u = -u;

#else   /* 採用しない予定 */
	/* swing door model */
	x = ( WLip*dt*dt*(Pb-p) + (2*mL+nLip*dt)*x1 - mL*x2 )/T;
	if( x < 0 )
	    x = 0.0;
	u = WLip*HLip*x/Cs*sqrt(2/RHO*fabs(Pb-p));
#endif
	
	ul[i] = u;
	p = pc_step(&pc,ul,i)*dt;

	pl[i] = p;

#ifdef LOGGING
	fprintf(logfile,"%e,%e,%e,%e,%e\n",now,x,y,u,p);
#endif
	/* message */
	rate = i*100/max_count; 
	if( !quiet && rate > done*5  ){/* 5% kizami */
	    fprintf(stderr,"%lu of %lu was done(%lu%%).\n",i,max_count,done*5);
	    done++; 
	}
    }/*for*/
    
#ifdef LOGGING
    fclose(logfile);
#endif
    free(ul);
    pc_free(&pc);
    if( lockfp ) fclose(lockfp);
    return pl;
}

/*
 * fundamental frequency of the last part of a sound by the normalised
 * autocorrelation, looked for between target/2 and 2*target.  Returns 0
 * when the sound is silent or not periodic.
 */
double window_f0( const double* x, unsigned long start, unsigned long n,
		  double target, double* rms )
{
    unsigned long len, lag, lo, hi, best = 0, L;
    double mean = 0.0, e0, r, rmax = -1.0, *rr, a, b, c, d, var = 0.0;

    len = n - start;
    for( L = start; L < n; L++ ) mean += x[L];
    mean /= len;
    for( L = start; L < n; L++ ) var += (x[L]-mean)*(x[L]-mean);
    *rms = sqrt(var/len);
    if( *rms < 0.005*Pb ) /* silent */
	return 0.0;

    lo = (unsigned long)floor(1/(2*target)/dt);
    hi = (unsigned long)ceil(2/target/dt) + 1;
    if( lo < 2 ) lo = 2;
    if( hi > len/2 ) hi = len/2;
    if( hi <= lo + 2 )
	return 0.0;
    rr = calloc( hi+2, sizeof(double) );
    for( lag = lo-1; lag <= hi+1; lag++ ){
	double s = 0.0, s1 = 0.0, s2 = 0.0;
	for( L = start; L + lag < n; L++ ){
	    a = x[L]-mean; b = x[L+lag]-mean;
	    s += a*b; s1 += a*a; s2 += b*b;
	}
	rr[lag] = ( s1 > 0 && s2 > 0 ) ? s/sqrt(s1*s2) : 0.0;
    }
    for( lag = lo; lag <= hi; lag++ )
	if( rr[lag] > rmax ) rmax = rr[lag];
    /* the shortest lag with a local maximum close to the best one, so
       that a multiple of the period is not taken */
    for( lag = lo; lag <= hi; lag++ ){
	if( rr[lag] >= rr[lag-1] && rr[lag] >= rr[lag+1] && rr[lag] >= 0.9*rmax ){
	    best = lag;
	    break;
	}
    }
    e0 = 0.0;
    if( best != 0 ){
	a = rr[best-1]; b = rr[best]; c = rr[best+1];
	d = a - 2*b + c;
	e0 = ( d < 0 ) ? 0.5*(a-c)/d : 0.0;
	if( e0 > 0.5 ) e0 = 0.5;
	if( e0 < -0.5 ) e0 = -0.5;
    }
    r = ( best != 0 ) ? rr[best] : 0.0;
    free(rr);
    if( best == 0 || r < 0.9 ) /* not periodic */
	return 0.0;
    return 1/((best + e0)*dt);
}

/*
 * frequency of a steady sound: the last two thirds of the second half must
 * both be periodic, agree within 10 cents, and not decay.  Returns 0
 * otherwise.
 */
double measure_f0( const double* x, unsigned long n, double target )
{
    double f1, f2, r1, r2;

    f1 = window_f0(x, n/2, n/2 + (n/2)/2, target, &r1);
    f2 = window_f0(x, n/2 + (n/2)/2, n, target, &r2);
    if( f1 <= 0 || f2 <= 0 )
	return 0.0;
    if( fabs(1200*log2(f2/f1)) > 10 || r2 < 0.7*r1 )
	return 0.0;
    return f2;
}

/*
 * -F: try lip parameters in short trials, then make the sound with the
 * candidates nearest to target_freq until one of them stays steady and
 * within target_tol for the whole duration.  Returns the sound (NULL when
 * none did) and sets sprng_angle, gLip, fs, fp.
 */
typedef struct { double A, g, s, c; } lip_cand;

static int cmp_cand( const void* a, const void* b )
{
    double x = fabs(((const lip_cand*)a)->c), y = fabs(((const lip_cand*)b)->c);
    return (x > y) - (x < y);
}

static void try_lip( double* ires, unsigned long nires, double A, double g,
		     double s, lip_cand** cand, int* nc, int* cap )
{
    double *pl, f;

    sprng_angle = A; gLip = g; fs = fp = s;
    pl = calc_blow(ires,nires);
    f = measure_f0(pl,max_count,target_freq);
    free(pl);
    if( f <= 0 ) return;
    if( *nc == *cap ){
	*cap = *cap ? 2 * *cap : 64;
	*cand = realloc(*cand, sizeof(lip_cand) * *cap);
    }
    (*cand)[*nc].A = A; (*cand)[*nc].g = g; (*cand)[*nc].s = s;
    (*cand)[*nc].c = 1200*log2(f/target_freq);
    (*nc)++;
}

double* search_lip( double* ires, unsigned long nires )
{
    static const double angles[] = { 45, 60, 70, 75 };
    static const double gaps[] = { 0.5e-3, 1.0e-3, 1.5e-3 };
    double save_ts = ts, A0 = sprng_angle, g0 = gLip, ratio, *pl, f, c;
    double best_c = 1e9, best_f = 0.0;
    lip_cand *cand = NULL, bestc = { 0, 0, 0, 0 };
    int ia, ig, na, ng, nc = 0, cap = 0, i, n0, tried = 0;

    unsigned long ntrial;

    na = angle_set ? 1 : (int)(sizeof(angles)/sizeof(angles[0]));
    ng = gap_set ? 1 : (int)(sizeof(gaps)/sizeof(gaps[0]));
    quiet = 1;
    ts = 0.5; /* short trials */
    /* the trials convolve the first 0.2 s of the response only (the sound
       that is written uses all of it) */
    ntrial = nires;
    if( ntrial > nires ) ntrial = nires;
    for( ia = 0; ia < na; ia++ )
	for( ig = 0; ig < ng; ig++ )
	    for( ratio = 0.6; ratio <= 1.4 + 1e-9; ratio += 0.05 )
		try_lip(ires, ntrial, angle_set ? A0 : angles[ia],
			gap_set ? g0 : gaps[ig], ratio*target_freq,
			&cand, &nc, &cap);
    /* refine around the best few */
    qsort(cand, nc, sizeof(lip_cand), cmp_cand);
    n0 = nc < 4 ? nc : 4;
    for( i = 0; i < n0; i++ ){
	lip_cand b = cand[i];
	for( ratio = -0.04; ratio <= 0.04 + 1e-9; ratio += 0.01 )
	    if( fabs(ratio) > 1e-9 )
		try_lip(ires, ntrial, b.A, b.g, b.s + ratio*target_freq,
			&cand, &nc, &cap);
    }
    qsort(cand, nc, sizeof(lip_cand), cmp_cand);

    /* make the sound with the nearest candidates */
    ts = save_ts;
    for( i = 0; i < nc && tried < 8 && fabs(cand[i].c) <= target_tol; i++, tried++ ){
	sprng_angle = cand[i].A; gLip = cand[i].g; fs = fp = cand[i].s;
	fprintf(stderr,"trying -A %g -g %g -s %.1f (trial %+.1f cents)\n",
		cand[i].A, cand[i].g*1000, cand[i].s, cand[i].c);
	pl = calc_blow(ires,nires);
	f = measure_f0(pl,max_count,target_freq);
	c = ( f > 0 ) ? 1200*log2(f/target_freq) : 1e9;
	if( fabs(c) <= target_tol ){
	    quiet = 0;
	    fprintf(stderr,"target %.2f Hz: -A %g -g %g -s %.1f sounds %.2f Hz (%+.1f cents)\n",
		    target_freq, cand[i].A, cand[i].g*1000, cand[i].s, f, c);
	    free(cand);
	    return pl;
	}
	if( fabs(c) < fabs(best_c) ){ best_c = c; best_f = f; bestc = cand[i]; }
	free(pl);
    }
    quiet = 0;
    if( best_f > 0 )
	fprintf(stderr,"target %.2f Hz: nearest steady sound -A %g -g %g -s %.1f: %.2f Hz (%+.1f cents)\n",
		target_freq, bestc.A, bestc.g*1000, bestc.s, best_f, best_c);
    else if( nc > 0 )
	fprintf(stderr,"target %.2f Hz: nearest in the short trials -A %g -g %g -s %.1f (%+.1f cents), not steady for %g s\n",
		target_freq, cand[0].A, cand[0].g*1000, cand[0].s, cand[0].c, ts);
    else
	fprintf(stderr,"target %.2f Hz: no lip parameters made a steady sound\n",
		target_freq);
    free(cand);
    return NULL;
}

int16* double_to_int16( double* data, double sf,unsigned long num )
{
    unsigned long i;
    int16 *out;

    out = malloc( sizeof(int16) * num );
    if( out == NULL ){
	fprintf(stderr,"cant assign memory to blow16\n");
	exit(255);
    }
    
    for( i = 0; i < num; i++ ){
	/* chop too large data */
	if( data[i] > sf )
	    out[i] = SHRT_MAX;
	else if ( data[i] < -sf )
	    out[i] = SHRT_MIN;
	else
	    out[i] = -data[i]/sf*SHRT_MIN; /* see limits.h */
    }

    return out;
}

/*
 * -M: blowing map.  For each mouth pressure and lip frequency the sound is
 * calculated; its frequency (when steady), the nearest resonance of the
 * bore, and the gain prms/P are written as a table, then a summary per
 * pressure and resonance.
 */
typedef struct { double P, flip, f, cents, prms; int n; } map_row;

static int find_resonances( double* ires, unsigned long nires, double** res )
{
    double fmax = 0.4/dt, f, *mag;
    int nf, i, np = 0;
    unsigned long k;

    if( fmax > 2000.0 ) fmax = 2000.0;
    nf = (int)fmax;
    mag = malloc(sizeof(double)*(nf+1));
    *res = malloc(sizeof(double)*(nf+1));
    for( i = 0; i <= nf; i++ ){
	double re = 0, im = 0, c = 1, sn = 0, c1, s1, t;
	f = i;
	c1 = cos(PI2*f*dt); s1 = -sin(PI2*f*dt);
	for( k = 0; k < nires; k++ ){
	    re += ires[k]*c; im += ires[k]*sn;
	    t = c*c1 - sn*s1; sn = c*s1 + sn*c1; c = t;
	}
	mag[i] = hypot(re,im);
    }
    /* a resonance is the largest |Z| within +-20 Hz (the truncated
       response has small ripples) */
    for( i = 21; i < nf; i++ ){
	int j, top = 1;
	for( j = i-20; j <= i+20 && top; j++ )
	    if( j >= 0 && j <= nf && j != i && mag[j] > mag[i] ) top = 0;
	if( top ) (*res)[np++] = i;
    }
    free(mag);
    return np;
}

static void blow_map( double* ires, unsigned long nires )
{
    double *res, *pl, flip, f0 = fs, f1 = fp, P;
    char *list = strdup(map_pressures), *tok;
    int np, nrow = 0, cap = 256, i, j, k;
    map_row *row = malloc(sizeof(map_row)*cap);

    if( f1 < f0 ) f1 = f0;
    np = find_resonances(ires,nires,&res);
    quiet = 1;
    printf("P,flip,f,n,cents,prms,gain\n");
    for( tok = strtok(list,","); tok; tok = strtok(NULL,",") ){
	P = atof(tok);
	if( P <= 0 ) continue;
	Pb = P;
	for( i = 0; ; i++ ){
	    map_row r;
	    flip = f0*pow(2.0,i*map_step/1200.0);
	    if( flip > f1*1.000001 ) break;
	    fs = fp = flip;
	    pl = calc_blow(ires,nires);
	    r.P = P; r.flip = flip; r.n = 0; r.cents = 0; r.prms = 0;
	    r.f = measure_f0(pl,max_count,flip);
	    if( r.f > 0 ){
		unsigned long a = max_count/2, m;
		double mean = 0, var = 0, best = 1e30;
		for( m = a; m < max_count; m++ ) mean += pl[m];
		mean /= (max_count - a);
		for( m = a; m < max_count; m++ ) var += (pl[m]-mean)*(pl[m]-mean);
		r.prms = sqrt(var/(max_count - a));
		for( k = 0; k < np; k++ ){
		    double c = 1200*log2(r.f/res[k]);
		    if( fabs(c) < best ){ best = fabs(c); r.n = k+1; r.cents = c; }
		}
		printf("%g,%.3f,%.3f,%d,%.1f,%.2f,%.5f\n",P,flip,r.f,r.n,r.cents,
		       r.prms,r.prms/P);
	    }else
		printf("%g,%.3f,,,,,\n",P,flip);
	    fflush(stdout);
	    free(pl);
	    if( nrow == cap ){ cap *= 2; row = realloc(row,sizeof(map_row)*cap); }
	    row[nrow++] = r;
	}
    }

    printf("# P,n,fres,count,lip_width,cents_lo,cents_hi,width,gain_max,gain_mean\n");
    for( i = 0; i < nrow; ){
	int e = i;
	while( e < nrow && row[e].P == row[i].P ) e++;
	for( k = 1; k <= np; k++ ){
	    int cnt = 0, best_a = -1, best_len = 0, a;
	    double gmax = 0, gsum = 0, lo = 1e30, hi = -1e30;
	    for( j = i; j < e; j++ ){
		if( row[j].n != k ) continue;
		cnt++;
		gsum += row[j].prms/row[j].P;
		if( row[j].prms/row[j].P > gmax ) gmax = row[j].prms/row[j].P;
	    }
	    if( cnt == 0 ) continue;
	    for( j = i; j < e; ){ /* longest contiguous run of flips on k */
		if( row[j].n != k ){ j++; continue; }
		for( a = j; j < e && row[j].n == k; j++ );
		if( j - a > best_len ){ best_len = j - a; best_a = a; }
	    }
	    for( j = best_a; j < best_a + best_len; j++ ){
		if( row[j].cents < lo ) lo = row[j].cents;
		if( row[j].cents > hi ) hi = row[j].cents;
	    }
	    printf("# %g,%d,%.1f,%d,%.0f,%.1f,%.1f,%.1f,%.5f,%.5f\n",row[i].P,k,
		   res[k-1],cnt,cnt*map_step,lo,hi,hi-lo,gmax,gsum/cnt);
	}
	i = e;
    }
    free(row); free(res); free(list);
}

int main( int argc, char* argv[])
{
    char* fname,*s,header[1024];
    FILE *fin,*fout;
    double *ires,*blow;
    int16 *blow16;
    unsigned long ires_num;
    SoundInfo common;

    /* nen no tame */
    strcpy(outname,"");

    parse_opt(argc,argv);
    if( fp <= 0.0 ) fp = fs;
    fname = argv[optind];

    fin = fopen(fname,"r");
    if( fin == NULL ){
	fprintf(stderr,"cant open file %s\n",fname);
	exit(255);
    }
    
    if( strlen(outname) == 0 ){
	strcpy(outname,fname);
	s = strrchr(outname,'.');
	if( s == NULL ){
	    strcat(outname,".wav");
	}else{
	    strcpy(s,".wav");
	}
    }
    /* printf("%s\n",outname); */
    
    ires = 
	read_ires(fin,&dt,&ires_num); /* memory is allocated automatically */
    fclose(fin);

#if 0
    printf("count = %ld, dt = %.8e \n",ires_num,dt );
    for( i = 0 ; i < ires_num; i++ ){
	printf("%f\n",ires[i]);
    }
#endif
    
    /* do calc */
    /* never read past the response (the default 2048 did at 4000 Hz) */
    if( conv_num == 0 || conv_num > ires_num )
      conv_num = ires_num;
    if( map_pressures != NULL ){
	blow_map(ires,conv_num);
	return 0;
    }
    if( target_freq > 0 ){
	blow = search_lip(ires,conv_num);
	if( blow == NULL ){
	    fprintf(stderr,"no lip parameters sound steadily within %g cents of %g Hz\n",
		    target_tol, target_freq);
	    exit(1);
	}
    }else
	blow = calc_blow(ires,conv_num);

#if 0
    for(i = 0 ; i < max_count; i++ ){
	printf("%.10f\n",blow[i]);
    }
#endif

    /* make int16 data */
    blow16 = double_to_int16( blow, (Pramp > Pb ? Pramp : Pb)*scalefactor, max_count );

    /* make SoundInfo */
    common.numChannels = 1;
    common.numSampleFrames = max_count;
    common.sampleSize = 16;
    common.sampleRate = 1/dt;
    
    fout = fopen(outname,"wb");
    if( fout == NULL ){
	fprintf(stderr,"cant open %s to write\n",outname);
	exit(255);
    }
    
    sprintf(header,"Pb:%f,HLip:%f,DLip:%f,WLip:%f,nLip:%f,QLip:%f,CDia:%f,gLip:%f,angle:%f,ts:%f,fs:%f,fp:%f,ires:%s",Pb,HLip,DLip,WLip,nLip,QLip,CDia,gLip,sprng_angle,ts,fs,fp,fname);

    write_wav(fout,&common,blow16,header);
    fclose(fout);

    return 0;
}

