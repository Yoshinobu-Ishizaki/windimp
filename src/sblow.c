/*
 * $Id: sblow.c 3 2013-08-03 07:37:16Z yoshinobu $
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
static char vcid[] = "$Id: sblow.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

/* #define LOGGING */ /* writes a large log of every time step */

/* globals */
#define DSIZE 4096
#define RHO 1.14235 /* density of air (36.0deg) */
char outname[256]; /* output file name */

int upper_mode = 0;

/* 計算で必要な任意パラメータ */
double Pb = 1000.0;
double WLip = 5.0e-3; /* アパチュア幅 */
double aLip = 1.0; /* 唇受圧係数 */
double QLip = 5.0; /* 唇Q */
double fLip = 440.0; /* 唇共振周波数 */
double CDia = 20e-3; /* カップ直径 */
double yLip = 0.0e-3; /* アパチュア開き */

double ts = 0.2; /* 計算する時間 */
double scalefactor = 1.0; /* WAV を書き出すときの最大振幅係数 */
unsigned long max_count,conv_num = 0; /* 0: the whole impulse response */

/* これらは後に計算される */
double dt = 0.0; /* jikan kizami */
double wLip = 0.0; /* 唇共振角振動数 */
double Sc = 0.0; /* カップ断面積 */
double gm = 0.0;

static char* message[] = {
    "usage",
    " sblow [options] <impulse resp>",
    "与えられたインパルスレスポンスファイルを使って、",
    "計算で吹鳴データを作成し、WAV ファイルに書き出すプログラム。",
    "唇モデルはアパチュア開きにかかる外力が(呼気圧-カップ内圧)に比例するものとしてモデル化",
    "但し上向き発振のオプションの際には、アパチュア開き外力は(呼気圧+カップ内圧)に比例として計算",
    "この外力比例係数が下記の唇受圧係数である。",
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
    "u : 上向き発振として計算する",
    "",
    "p : 呼気圧(Pa) default = 1000(Pa)",
    "w : アパチュア幅 default = 5(mm)",
    "y : アパチュア開き default = 0(mm)",
    "a : 唇受圧係数(値を大きくすると圧力の影響を受けやすくなる) default = 1.0",
    "q : 唇Q値 default = 5.0",
    "f : 唇共振周波数(Hz) default=440Hz",
    "c : Mpcカップ直径 default = 20(mm)",
    "t : 計算する時間間隔(s) default=0.2sec",
    "s : 出力振幅の限界値の係数(限界=PxS Pa)",
    "n : レスポンスの畳み込みをする点数 default=0 (インパルス応答の全長)",
    "",
    "<impulse resp> : imp2implsで作成されたインパルス応答データ",
    "  このデータの時間刻みが計算の時間刻みとして使われる",
    NULL
};

void parse_opt(int argc,char* argv[])
{
    int c;

    while( ( c = getopt(argc,argv,"hvo:up:w:y:a:q:f:c:t:s:n:")) != EOF ){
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
	case 'u':
	    upper_mode = 1;
	    break;
	case 'p':
	    Pb = atof(optarg);
	    break;
	case 'w':
	    WLip = atof(optarg) / 1000.0;
	    break;
	case 'y':
	    yLip = atof(optarg) / 1000.0;
	    break;
	case 'a':
	    aLip = atof(optarg);
	    break;
	case 'q':
	    QLip = atof(optarg);
	    break;
	case 'f':
	    fLip = atof(optarg);
	    break;
	case 'c':
	    CDia = atof(optarg)/1000.0;
	    break;
	case 't':
	    ts = atof(optarg);
	    break;
	case 's':
	    scalefactor = atof(optarg);
	    break;
	case 'n':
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
 * 2004.05.12の石崎ノートに基づく。
 * 単純な外向き発振と上向き発振を逐次計算
 * u,pの計算部分は離散化したベルヌイの法則とインパルスレスポンス畳み込みの2方程式を
 * 連立してuの2次方程式となったものをあらかじめ解いた解を使っている。
 */
double* calc_blow(double *ires ,unsigned long nires)
{
    unsigned long i,j,rate,done=0;
    double *pl,*ul,*xl,*vl;
    double x,p,u,v,x1,p1,u1,v1;
    double z0,eta,ww,xx,mm;
    double A,D,E,F;

#ifdef LOGGING
    FILE* logfile;
    logfile = fopen("sblow.log","w");
    fprintf(logfile,"time,x,v,u,p\n");
#endif
    /* 実はul,xl,vlは必要ないようにプログラムすることも出来るが,将来の拡張用に */
    pl = m_malloc( sizeof(double) * max_count );
    ul = m_malloc( sizeof(double) * max_count );
    xl = m_malloc( sizeof(double) * max_count );
    vl = m_malloc( sizeof(double) * max_count );

    /* 計算に必要な係数 */
    z0 = ires[0];
    eta = wLip/QLip;
    ww = wLip*wLip;

    /* 初期設定 */
    pl[0] = 0.0;
    ul[0] = 0.0;
    xl[0] = yLip;
    vl[0] = 0.0;

    for(i = 1 ; i < max_count ; i++){
	/* LOOP */
	p1 = pl[i-1];
	u1 = ul[i-1];
	x1 = xl[i-1];
	v1 = vl[i-1];

	/* vを計算 */
	if( ! upper_mode )
	    v = v1 + dt * ( aLip*(Pb - p1) - eta*v1 - ww * (x1-yLip) );
	else
	    v = v1 + dt * ( aLip*(Pb + p1) - eta*v1 - ww * (x1-yLip) );

	/* xを計算 */
	x = x1 + dt * v;
	if( x < 0 ){
	    x = 0.0;
	    v = -x1/dt; /* これは必要だろうか? -> これがある状態で計算がうまく行った */
	}

	/* 後の計算のための準備 */
	xx = x * x;
	mm = MIN(i,nires);
	A = 0.0;
	for( j = 0 ; j < mm; j++ ){
	    A += ires[j+1]*ul[i-j-1];
	}
	A *= dt;
	
	/* uを計算 */
	if( x > 0 ){
	    D = 0.5 * dt * z0 * gm * xx;
	    E = gm * xx * ( A - Pb );

	    F = D*D - E;
	    if( F < 0 ){
		/* 
		 * 判別式が負の場合は、u = D - sqrt(-F)にする。
		 * これは u^2 = gm*xx*(p-Pb) の場合の解である。
		 →むちゃくちゃなノイズ発振とかになってよろしくない。
		u = D - sqrt(-F);
		 */
		/*
		 * では単純に0で置き換えてしまってはどうか?
		 →やはりノイズ発振となり、かえってプログラムとしては使いづらい。
		 エラーで異常終了した方がまし。
		u = 0.0;
		 */

		fprintf(stderr,"Error: \"u = -D + sqrt(F)\" is a complex number\n");
		fprintf(stderr,"x=%e,A=%e,D=%e,E=%e,F=D*D-E=%e\n",x,A,D,E,F);
		fprintf(stderr,"u = %f + %f I\n",-D,sqrt(-F));
		exit(255);

	    }else{
		u = -D + sqrt(F);
	    }
	}else{
	    u = 0.0;
	}
	
	/* pを計算 */
	p = dt * z0 * u + A;

	/* 計算された値を記憶 */
	xl[i] = x;
	vl[i] = v;
	ul[i] = u;
	pl[i] = p;
	
#ifdef LOGGING
	fprintf(logfile,"%e,%e,%e,%e,%e\n",(double)i*dt,x,v,u,p);
#endif
	/* message */
	rate = i*100/max_count; 
	if( rate > done*5  ){/* 5% kizami */
	    fprintf(stderr,"%lu of %lu was done(%lu%%).\n",i,max_count,done*5);
	    done++; 
	}
    }/* next i */
    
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

    /* 計算で必要な定数を計算しておく */
    wLip = PI2 * fLip; /* 角振動数 */
    Sc = PI * CDia * CDia / 4;
    gm = WLip*WLip/Sc/Sc * 2 / RHO;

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
    
    /* dtは読み込んだときに計算される */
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
    
    sprintf(header,"Pb:%f,WLip:%f,yLip:%f,aLip:%f,QLip:%f,upper_mode:%d,fLip:%f,CDia:%f,ts:%f,name:%s",
	    Pb,WLip,yLip,aLip,QLip,upper_mode,fLip,CDia,ts,fname);

    write_wav(fout,&common,blow16,header);
    fclose(fout);

    return 0;
}

