/*
 * $Id: tblow.c 3 2013-08-03 07:37:16Z yoshinobu $
 * 与えられたインパルスレスポンスファイルを使って、計算で吹鳴データを
 * 作成し、WAV ファイルに書き出すプログラム
 * blow.cを元に書き換えた。
 * アパチュアでのモデルを横振動として、なるべく少ないパラメータの与え方で済むようにしてある。
 * 2004.05.11の石崎メモに基づく。
 * どうにもうまく発振しなかった。
 */

#include "kutils.h"
#include "sound.h"
#include <limits.h>
#include <getopt.h>
#include <string.h>

extern int optind;
extern char* optarg;

#ifndef lint
static char vcid[] = "$Id: tblow.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

/* #define LOGGING */ /* writes a large log of every time step */

/* globals */
#define DSIZE 4096
#define RHO 1.14235 /* density of air (36.0deg) */
char outname[256]; /* output file name */
double Pb = 1000.0;
double WLip = 10.0e-3; /* アパチュア幅 */
double DLip = 5.0e-3; /* 唇受圧高さ */
double HLip = 0.5e-3; /* アパチュア開き 大体0.5mmぐらいか */
double QLip = 5.0; /* 唇Q */
double fLip = 440.0; /* 唇共振周波数 */
double nLip = 0.01;
double ts = 0.2; /* 計算する時間 */
double CDia = 20e-3; /* カップ直径 */
double scalefactor = 1.0; /* WAV を書き出すときの最大振幅係数 */
unsigned long max_count,conv_num = 0; /* 0: the whole impulse response */

/* これらは後に計算される */
double dt = 0.0; /* jikan kizami */
double wLip = 0.0; /* 唇共振角振動数 */

static char* message[] = {
    "usage",
    " tblow [options] <impulse resp>",
    "与えられたインパルスレスポンスファイルを使って、",
    "計算で吹鳴データを作成し、WAV ファイルに書き出すプログラム。",
    "唇モデルは縦振動として、計算する。",
    "",
    "基本的には入力ファイルの拡張子を.wavに置き換えたファイルが作成される。",
    "音データ振幅の限界は呼気圧に等しくなるように取ってあるが",
    "低い音では限界を越える場合がある。",
    "その場合は-Sを指定することでS倍の限界値を設定することが出来る。",
    "",
    "options",
    "h : HELP表示",
    "v : VERSION表示",
    "o : デフォルトの代わりに出力ファイル名を指定する",
    "",
    "P : 呼気圧(Pa) default=1000(Pa)",
    "W : アパチュア幅 default=10(mm)",
    "D : 唇受圧高さ default=5(mm)",
    "H : アパチュアの開き default = 0.5mm",
    "Q : 唇Q値 default = 5.0",
    "n : 唇粘性 default = 0.01",
    "C : Mpcカップ直径 default = 20(mm)",
    "f : 唇共振周波数(Hz) default=440Hz",
    "t : 計算する時間間隔(s) default=0.2sec",
    "S : 出力振幅の限界値の係数(限界=PxS Pa)",
    "N : レスポンスの畳み込みをする点数 default=0 (インパルス応答の全長)",
    "",
    "<impulse resp> : imp2implsで作成されたインパルス応答データ",
    "  このデータの時間刻みが計算の時間刻みとして使われる",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hvo:P:W:D:H:Q:n:C:f:t:S:N:")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    exit(0);
	    break;
	case 'v':
	    fprintf(stderr,"tblow %s\n",vcid);
	    exit(0);
	    break;
	case 'o':
	    strcpy(outname,optarg);
	    break;
	case 'P':
	    Pb = atof(optarg);
	    break;
	case 'W':
	    WLip = atof(optarg) / 1000.0;
	    break;
	case 'D':
	    DLip = atof(optarg) / 1000.0;
	    break;
	case 'H':
	    HLip = atof(optarg)/1000.0;
	case 'Q':
	    QLip = atof(optarg);
	    break;
	case 'n':
	    nLip = atof(optarg);
	    break;
	case 'C':
	    CDia = atof(optarg)/1000.0;
	    break;
	case 'f':
	    fLip = atof(optarg);
	    break;
	case 't':
	    ts = atof(optarg);
	    break;
	case 'S':
	    scalefactor = atof(optarg);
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

    buf = m_malloc( sizeof(double) * DSIZE );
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
	    buf = m_realloc( buf, sizeof(double) * count );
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
 * u[i]をまずダミー計算し、それを元に収束計算する。
 */
double* calc_blow(double *ires ,unsigned long nires)
{
    unsigned long i,j,rate,done=0;
    double *pl,*ul,*xl;
    double x,p,u,mm,u1,p1,tt,tw,T,A,B,C,x1,x2;
    double mL,SC;

#ifdef LOGGING
    FILE* logfile;
    logfile = fopen("tblow.log","w");
    fprintf(logfile,"time,x,u,p\n");
#endif

    pl = m_malloc( sizeof(double) * max_count );
    ul = m_malloc( sizeof(double) * max_count );
    xl = m_malloc( sizeof(double) * max_count );

    /* 計算に必要な係数 */
    mL = nLip*QLip/wLip; /* 質量に相当する */
    SC = PI * CDia * CDia / 4;
    tt = 1/dt/dt;
    tw = wLip/QLip/dt;
    T = 1/(tt + tw + wLip*wLip);
    A = 2*tt + tw;
    B = WLip*HLip/SC * sqrt(2/RHO);
    C = WLip*DLip/mL;

    /* 初期設定 */
    pl[0] = 0.0;
    ul[0] = 0.0;
    xl[0] = 0.0;
    x2 = 0.0;

    for(i = 1 ; i < max_count ; i++){
	/* LOOP */
	p1 = pl[i-1];
	u1 = ul[i-1];
	x1 = xl[i-1];
	if( i > 1 ){
	    x2 = xl[i-2];
	}

	/* xを計算 */
	x = ( C*(Pb-p) + A*x1 - tt*x2 )*T;
	if( x < -HLip )
	    x = -HLip;
	xl[i] = x;

	/* xとp1からuを計算 */
	u = B * ( 1 + x/HLip) * sqrt(fabs(Pb - p1));
	if( Pb < p1 ){
	    u = -u;
	}
	ul[i] = u;

	/* pを計算 */
	mm = MIN(i,nires);
	for( j = 0 ; j <= mm; j++ ){
	    p += ires[j]*ul[i-j];
	}
	p *= dt;
	pl[i] = p;
	
	/* debug */
	/*  fprintf(stderr,"k,p,u,x = %d,%f,%f,%f\n",k,p,u,x); */

#ifdef LOGGING
	fprintf(logfile,"%e,%e,%e,%e\n",(double)i*dt,x,u,p);
#endif
	/* message */
	rate = i*100/max_count; 
	if( rate > done*5  ){/* 5% kizami */
	    fprintf(stderr,"%lu of %lu was done(%lu%%).\n",i,max_count,done*5);
	    done++; 
	}
    }
    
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
    wLip = PI2 * fLip; /* 角振動数 */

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
    /* データの長さ */
    max_count = ts/dt;
    
    /* do calc */
    /* never read past the response (the default 2048 did at 4000 Hz) */
    if( conv_num == 0 || conv_num > ires_num )
      conv_num = ires_num;
    blow = calc_blow(ires,conv_num);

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
    
    sprintf(header,"Pb:%f,WLip:%f,DLip:%f,HLip:%f,QLip:%f,nLip:%f,CDia:%f,fLip:%f,ts:%f,name:%s",
	    Pb,WLip,DLip,HLip,QLip,nLip,CDia,fLip,ts,fname);

    write_wav(fout,&common,blow16,header);
    fclose(fout);

    return 0;
}

