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

#define LOGGING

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
double fp = 440.0;
double scalefactor = 1.0;
double sprng_angle = 45.0;
double xmax = 0.0; /* 0.8E-3; */
double ymax = 0.0; /* 0.15E-3; */
double y0Lip = 0.5E-3; /* rest opening of the shutter (vertical) motion */
double attack_time = 0.0;
double dt = 0.0; /* jikan kizami */
unsigned long max_count,conv_num = 0; /* 0: the whole impulse response */
double duffing = 0.0; /* これ以下だと振動が無くなる */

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
    "p : 唇共振周波数の終了値(Hz) default=440Hz",
    "a : アタック時間を指定(s)(この間に0->Pまで呼気圧が増大する)default=0.0",
    "S : 出力振幅の限界値の係数(限界=PxS Pa)",
    "A : 唇バネの角度を指定する。0°なら前後方向,90°なら垂直方向のバネとなる",
    "    (default 45°は等方的唇を仮定していることにもなる。)",
    "N : p=g*u畳み込み積分の点数を指定する default=0 (インパルス応答の全長)",
    "g : 上下方向(シャッター)の唇の静止時の開き(mm) default=0.5mm",
    "    上下方向は アパチュア内の圧力(噴流のベルヌーイ圧 = p)と口腔の P の差",
    "    -W*D*(P-p) で閉じる向きに押される。",
    "",
    "<impulse resp> : imp2implsで作成されたインパルス応答データ",
    "  このデータの時間刻みが計算の時間刻みとして使われる",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,
			"hvo:S:P:H:D:W:C:n:Q:x:y:Y:t:s:p:a:A:N:g:")) != EOF ){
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
	    y0Lip = atof(optarg)*0.001;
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
	    break;
	case 'N':
	    conv_num = atol(optarg);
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
 * calculate blew sound 
 */
double* calc_blow(double *ires ,unsigned long nires)
{
    unsigned long i,j,rate,done=0;
    double *pl,*ul;
    double x,y,p,u,mm,x1,x2,y1,y2,mL,kL,f,Cs,T,kx,ky,sa,Tx,Ty,now;
    double P;

#ifdef LOGGING
    FILE* logfile;
    logfile = fopen("blow.log","w");
    fprintf(logfile,"tm,x,y,u,p\n");
#endif

    max_count = ts/dt;
    pl = malloc( sizeof(double) * max_count );
    ul = malloc( sizeof(double) * max_count );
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

    for(i = 0 ; i < max_count ; i++){
	if( i == 0 ){
	    x1 = x2 = 0.0;
	    y1 = y2 = y0Lip; /* the shutter starts at its rest opening */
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

	/* LOOP */
	if( fs != fp ){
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

#if 1
	/* 2-dimensional model */
	x = ( WLip*HLip*dt*dt*(P-p) + (2*mL+nLip*dt)*x1 - mL*x2 )/Tx;
	/* vertical (shutter) motion: the jet through the aperture has the
	   Bernoulli pressure P - rho v^2/2 = p (the jet separates at the
	   exit), the mouth side of the lip has P, so the net force
	   -W*D*(P-p) closes the lips when the pressure difference (and the
	   speed of the jet) grows.  The spring pulls back to the rest
	   opening y0Lip.  (Up to 1.4.0 the force was +W*D*p around 0.) */
	y = ( -WLip*DLip*dt*dt*(P-p) + ky*dt*dt*y0Lip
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
	mm = MIN((i+1),nires);
	
	for( p = 0.0, j = 0 ; j < mm; j++ ){
	    p += ires[j]*ul[i-j];
	}
	p *= dt;

	pl[i] = p;

#ifdef LOGGING
	fprintf(logfile,"%e,%e,%e,%e,%e\n",now,x,y,u,p);
#endif
	/* message */
	rate = i*100/max_count; 
	if( rate > done*5  ){/* 5% kizami */
	    fprintf(stderr,"%lu of %lu was done(%lu%%).\n",i,max_count,done*5);
	    done++; 
	}
    }/*for*/
    
#ifdef LOGGING
    fclose(logfile);
#endif
    return pl;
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
    blow = calc_blow(ires,conv_num);

#if 0
    for(i = 0 ; i < max_count; i++ ){
	printf("%.10f\n",blow[i]);
    }
#endif

    /* make int16 data */
    blow16 = double_to_int16( blow, Pb*scalefactor, max_count );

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
    
    sprintf(header,"Pb:%f,HLip:%f,DLip:%f,WLip:%f,nLip:%f,QLip:%f,CDia:%f,y0Lip:%f,angle:%f,ts:%f,fs:%f,fp:%f,ires:%s",Pb,HLip,DLip,WLip,nLip,QLip,CDia,y0Lip,sprng_angle,ts,fs,fp,fname);

    write_wav(fout,&common,blow16,header);
    fclose(fout);

    return 0;
}

