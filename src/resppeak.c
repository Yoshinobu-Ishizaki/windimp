/* 
 * imppeakと同じ計算方法で、ARSISのrespファイルからピーク値を計算する
 * プログラムARSISのピーク認識とは全くアルゴリズムが異なる上に、
 * ARSISのようにはTabledataをカーブフィットしない。
 * このプログラムは相当スパゲッティになっているので、いずれ整理が必要。
  * $Id: resppeak.c 3 2013-08-03 07:37:16Z yoshinobu $
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <math.h>
#include "cephes.h"
#include "kutils.h"
#include "xydata.h"
#include "calc_peak.h"

#define MAX_PEAK_NUM 32

extern int optind;
extern char *optarg;

int fit_width = 3;
int fitting = 1;
int use_drsp = 0;

char out_name[256];

static char* message[] = {
    "resppeak: usage",
    " resppeak [-hnd] [-f fit_degree] [-o outfile] [.resp file]",
    " resppeakはARSISの.respファイルを読み込み、そのピーク値を計算し,",
    " 見つかったピークの数だけ表示します。",
    " ARSISのプログラムとはピーク認識アルゴリズムは異なるし、",
    " Tabledataをカーブフィットしません。",
    " ARSISの発振器をNF1930やAG1200で代用した場合、約100Hz以下の低域で",
    " ARSISプログラムに搭載してあるTabledataのカーブフィット部分が、",
    " かえって真値から大きく外れる結果を計算してしまうので、このプログラムを作成した。",
    "",
    " -h : このメッセージを表示",
    " -f : カーブフィットする点数を設定します。(default:3)",
    " -n : カーブフィットしません",
    " -o : 出力ファイル名を指定する。",
    "      指定しなければ入力ファイルの拡張子を.resp.resに変更した",
    "      ファイルが作成される。",
    " ",
    NULL
};

/* conflict with mensur.c */
#if 1 
int conv_line( char* str,double* x,double* y,double* z )
{
    char* delim = ",";
    char* tok;
    int success = 0;
    
    *x = *y = *z = 0;

    tok = strtok(str,delim);
    if( tok != NULL ){
	*x = atof(tok);
    }
    tok = strtok( NULL,delim );
    if( tok != NULL ){
	*y = atof(tok);
    }
    tok = strtok( NULL,delim );
    if( tok != NULL ){
	*z = atof(tok);
	success = 1;
    }
#ifdef DEBUG
    printf( "x,y,z = %f,%f,%f\n",*x,*y,*z );
#endif
    return success;
}
#endif

void low_filter( int num,double* inData,double *outData )
{
    int n = 21,i,k;
    int i1 = 0;
    int i2 = 0;
    double sum;
    double d[21];

    /* カットオフ0.1の場合 */
    double h[21] = {
	-0, -0.000508734, -0.00361353, -0.00891358, -0.0107735, 3.89804e-18,
	0.0306143, 0.0801119, 0.136911, 0.182519, 0.2, 0.182519, 0.136911,
	0.0801119, 0.0306143, 3.89804e-18, -0.0107735, -0.00891358, -
	0.00361353, -0.000508734, -0,
    };
    /* カットオフ0.2の場合 */
    /*
      double h[21] = {
      -0, -0.00082315, -0.00223328, 0.00550889, 0.0174318, -7.79608e-18,
      -0.049535, -0.0495119, 0.0846158, 0.295322, 0.4, 0.295322, 0.0846158, -
      0.0495119, -0.049535, -7.79609e-18, 0.0174318, 0.00550889, -
      0.00223328, -0.00082315, -0,
      };
      */
    /* カットオフ0.3の場合 */
    /*
      double h[21] = {
      -0, -0.00082315, 0.00223328, 0.00550889, -0.0174318, 1.16941e-17,
      0.049535, -0.0495119, -0.0846158, 0.295322, 0.6, 0.295322, -0.0846158,
      -0.0495119, 0.049535, 1.16941e-17, -0.0174318, 0.00550889, 0.00223328,
      -0.00082315, -0
      };
      */
    /* init d[] */
    for( i = 0; i<21; i++){
	d[i] = 0.0;
    }

    for( k = 0 - n/2 ; k < num + n/2; k++ ){
	for( i = n-2; i >= 0; i--){
	    d[i+1] = d[i];
	}
      
	if( k < num ){
	    /* scanf( "%lf",&d[0]); */
	    d[0] = inData[i1];
	    i1++;
	}else{
	    d[0] = 0.0;
	}
      
	sum = 0.0;
	for( i = 0; i < n ; i++ ){
	    sum += d[i] * h[i];
	}
      
	if( k >= 0){
	    /* printf("%lf\n",sum ); */
	    outData[i2] = sum;
	    i2++;
	}
    }
}

void parse_opt(int argc,char* argv[])
{
    int c;
    
    while( (c = getopt(argc,argv,"hf:no:")) != EOF ){
	switch(c){
	case 'h':
	    usage(message);
	    break;
	case 'v':
	    break;
	case 'f':
	    fit_width = atoi(optarg);
	    break;
	case 'n':
	    fitting = 0;
	    break;
	case 'o':
	    strcpy(out_name,optarg);
	    break;
	case '?':
	    break;
	}
    }
}

int main(int argc,char* argv[])
{
    char *filename,*ss;
    FILE *file,*fout;
    struct xylist *xy;
    struct xy *d,*pxy;
    char s[MAX_LINE_BUF];
    double *y1,*p,y,*y2;
    double x,tbl,rdat,max;
    unsigned int i,j,ln,found,found2,idx[MAX_PEAK_NUM],idx2[MAX_PEAK_NUM];
    unsigned int maxid = 0,from,span;

    double *buf,px,py;

    ln = 801; /* num of resp data */
    /* init out_name */
    strcpy(out_name,"");

    parse_opt(argc,argv);
    span = 2 * fit_width +1;

    /* read data */
    filename = argv[optind];
    file = fopen(filename,"r");
    if( file == NULL ){
	fprintf(stderr,"cant open file %s\n",filename);
	exit(-1);
    }
    xy = m_malloc(sizeof(struct xylist));
    xy->data = m_malloc(sizeof(struct xy)*ln);
    xy->count = ln;

    /* skip first 33 lines */
    for( i = 0; i < 32; i++)
	fgetstr(s,MAX_LINE_BUF,file);

    d = xy->data;
    while(fgetstr(s,MAX_LINE_BUF,file) != NULL ){
	conv_line(s,&x,&tbl,&rdat);
	y = rdat - tbl;
	    
	d->x = x;
	d->y = y;
	d++;
    }

    /* y値のベクトル*/
    y1 = (double*)m_malloc(sizeof(double)*ln);
    y2 = (double*)m_malloc(sizeof(double)*ln);
    d = xy->data;
    p = y1;
    for(i = 0; i < xy->count; i++,d++,p++)
	*p = d->y;
    /* smoothingすべきか否か */
       y2 = memcpy(y2,y1,sizeof(double)*xy->count );    
       low_filter(xy->count,y2,y1);
    
#if 0
    for( i = 0; i<ln; i++){
	printf("%f\n",y1[i]);
    }
#endif

    buf = (double*)m_malloc(sizeof(double) * span);
    
    /* peak候補の検索 */
    found = 0;
    for( i = 0; i < xy->count - span; i++ ){
	for( j = 0; j < span; j++ ){
	    buf[j] = y1[ i+j ];
	}
	
	max = buf[0];
	for( j = 1; j < span; j++ ){
	    if( max < buf[j] ){
		max = buf[j];
		maxid = j;
	    }
	}
	
	if( ( max > buf[0]) && ( max > buf[span-1]) ){
	    /* 発見 */
	    idx[found] = maxid + i;
	    found++;
	    i += (span-1); /* 発見したのでspan-1つ飛ばす */
	}

	if( found >= MAX_PEAK_NUM )
	    break; /*exit loop*/
    }

    /* 見つかったピークのうち、隣のピークとのレベル差が
       10dB以上あるものはノイズと見なし、削除 */
    /* 低域側からやると、真のピークまでノイズとみなすことがあるので、
       高音域側からやる*/
    for( i = 0; i<found; i++){ 
	idx2[i] = idx[found-1 - i];
	/*  printf(":%d\n",idx2[i]); */
    }
    found2 = found;
    for( i = 0,j = 0; i < found2; i++){
	if( i == 0 ){
	  idx[j] = idx2[i];
	  y = y1[idx2[i]];
	  j++;
	  continue;
	}
	if( fabs( y - y1[idx2[i]] ) > 10 ){ /* abs() truncated the double to int */
	    found--;
	}else{
	    idx[j] = idx2[i];
	    y = y1[idx2[i]];
	    j++;
	}
    }
    
    /* 逆順になっているはずなので戻す */
    for( i = 0; i<found; i++){
      idx2[i] = idx[found-1 - i];
    }
    for( i = 0; i<found; i++){
      idx[i] = idx2[i];
      printf("%d\n",idx[i]);
    }

    /* outfileの準備 */
    /* parse_optの中でout_nameが指定されていない場合 */
    if( strlen(out_name) == 0 ){
	strcpy(out_name,filename);
	ss = strrchr(out_name,'.');
	if( ss == NULL ){
	    strcat(out_name,".resp.res");
	}else{
	    strcpy(ss,".resp.res");
	}
    }
	
    fout = fopen(out_name,"w");
    if( fout == NULL ){
	fprintf(stderr,"cant open file %s to write\n",out_name);
	exit(-1);
    }
    
    /* find fitted peak */
    /* 元データであるy2を使う*/
    if( fitting > 0 ){
	pxy = (struct xy*)malloc( sizeof(struct xy) * found );
	if( pxy == NULL )
	    exit(-1);
	
	d = pxy;
	for( i = 0; i < found ; i++,d++){
	    from = idx[i] - fit_width ;
	    for( j = 0; j < span ; j++){
		/* *(buf+j) = (xy->data + from + j)->y; */
		*(buf+j) = *(y2 + from +j);
	    }
	    calc_peak( buf,span, &px,&py );
	    d->x = (xy->data + idx[i])->x + px;
	    d->y = py;
	}
	
	if( fout != NULL ){
	    /* printf("peak found... \n"); */
	    fprintf(fout,"peaks of %s\n",filename);
	    d = pxy;
	    for( i = 0; i < found; i++,d++){
		/* d = xy->data + idx[i]; */
		if( d->x < 20 )
		    continue;
		fprintf(fout,"%f,%f\n",d->x,d->y);
	    }
	}
	
    }else{ /* do not fit */
	/* fit_width = 0 so do not fit data */
	/* printing */
	if( fout != NULL ){
	    fprintf(fout,"peaks of %s\n",filename);
	    for( i = 0; i < found; i++){
		d = xy->data + idx[i];
		p = y2 + idx[i];
		if( d->x < 20 )
		    continue;
		fprintf(fout,"%f,%f\n",d->x,*p);
	    }
	}
    }
    
    fclose(fout);

    return 0;
}
