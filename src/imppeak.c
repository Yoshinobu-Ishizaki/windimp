/*
 * $Id: imppeak.c 3 2013-08-03 07:37:16Z yoshinobu $
 * impedanceの計算結果からピーク値を計算する
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

#include "mconf.h"
#include <glib.h>

#include <gsl/gsl_vector.h>

#include <locale.h>

#include "kutils.h"
#include "xydata.h"
#include "polyfit.h"
#include "note.h"

#define MAX_LINE_BUF 1024
#define MAX_PEAK_NUM 128

static char* prgname = "imppeak";

extern int optind;
extern char *optarg;

int fit_width = 3;
int fitting = 1;
int use_drsp = 0;

double base_freq = 440.0;

char out_name[1024]; /* オーバーフローの恐れ? */

static char* message[] = {
  "Usage: imppeak [OPTIONS] \"file.imp\"",
  " 指定したfile.impファイルを読み込み、そのピーク値を計算しその値を表示する。",
  "",
  " -h : このメッセージを表示",
  " -v : バージョンを表示",
  " -f : カーブフィットする点数を設定します。(default:3)",
  " -n : カーブフィットしません",
  " -d : impそのままではなく、drspに相当するドライバーズ特性を計算してから",
  "      ピークを計算する(デフォルトはオフ)",
  " -o : 出力ファイル名を指定する。指定しなければ入力ファイルの拡張子を.resに変更したファイルが作成される。",
  NULL
};

void low_filter( int num,double* inData,double *outData )
{
  int n = 21,i,k;
  int i1 = 0;
  int i2 = 0;
  double sum;
  double d[21] = {0}; /* delay line; was uninitialised, so the first outputs used garbage */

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

  /* The filter is symmetric, so output k is centred on input k.  The loop
     used to run n/2 steps too long: it wrote n/2 values past the end of
     outData, and (k < num instead of i1 < num) read n/2 values past the end
     of inData instead of zero padding. */
  for( k = 0 - n/2 ; k < num; k++ ){
    for( i = n-2; i >= 0; i--){
      d[i+1] = d[i];
    }

    if( i1 < num ){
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

  while( (c = getopt(argc,argv,"hf:ndo:")) != EOF ){
    switch(c){
    case 'h':
      usage(message);
      break;
    case 'v':
      show_version(prgname);
      break;
    case 'f':
      fit_width = atoi(optarg);
      break;
    case 'n':
      fitting = 0;
      break;
    case 'd':
      use_drsp = 1;
      break;
    case 'o':
      strcpy(out_name,optarg);
      break;
    case '?':
      break;
    }
  }
}

/*
 * read imp file
 */
struct xylist* read_from_imp_file( char* filepath )
{
  GIOChannel *ch;
  GError *er = NULL;
  GString *str;
  GIOStatus st;
  gchar **tokens;
  size_t i,num = 1024;

#if 1
  gchar* utfname;
  const gchar *charset;
  gsize c1,c2;

  g_get_charset(&charset);
  fprintf(stderr,"current charset : %s\n",charset);

  /*utfname = g_filename_to_utf8(filepath,-1,&c1,&c2,&er);*/
  utfname = g_convert(filepath,-1,"UTF-8",charset,&c1,&c2,&er);
  fprintf(stderr,"readpath : %s\n", filepath);
  fprintf(stderr,"utf8 name : %s\n", utfname);

  if(g_file_test(utfname,G_FILE_TEST_EXISTS)){
    printf("file %s is exist\n",utfname);
  }else{
    printf("file %s not exist\n",utfname);
  }

#endif
  struct xylist *xy; /* allocate new */

  xy = create_xylist( num );

  ch = g_io_channel_new_file( utfname,"r",&er );
  /* how about setting charset */
  if( ch == NULL ){
    fprintf(stderr,"file open error %d:%s\n",er->code,er->message);
  }
  str = g_string_sized_new( BUFSIZE );

  st = g_io_channel_read_line_string(ch,str,NULL,&er); /* first line */
  i = 0;
  while( (st = g_io_channel_read_line_string(ch,str,NULL,&er)) == G_IO_STATUS_NORMAL ){
    if( str->str[0] == CM_CHAR ) continue;

    /* split to frq,re,im,mag */
    tokens = g_strsplit( str->str,",",-1);

    if( i >= xy->count ){
      num = xy->count + 1024;
      resize_xylist( xy, num );
    }

    xy->data[i].x = atof(tokens[0]); /* frq */
    xy->data[i].y = atof(tokens[3]); /* mag */

    g_strfreev(tokens);

    i++;
  }
  resize_xylist( xy, i );

  g_io_channel_unref( ch );
  g_string_free( str,TRUE );

  return xy;
}

/*
 * xylistからyのみのデータを作る
 * use_drsp = 1ならdrsp化も行う。
 */
double* make_y_data( struct xylist* xy, int use_drsp )
{
  struct xy *d;
  double *y1,*p,*plast,*q,drs,*y2;
  unsigned int i,j,k;

  y1 = (double*)malloc(sizeof(double) * xy->count);

  d = xy->data;
  p = y1;
  for(i = 0; i < xy->count; i++,d++,p++){
    *p = d->y;
  }
  /* low_filter(xy->count,y1,y2); */

  /* drsp */
  if( use_drsp ){
    p = y1;
    plast = y1 + xy->count;
    for( i = 0; i < xy->count; i++,p++ ){
      if( i > 0 && i < xy->count / 2 ){
	j = i; drs = 0.0; q = p; k = 0;
	while( q < plast ){
	  drs += *q;
	  q += j;
	  k++;
	}
	*p = drs / k;
      }
    }
#if 0
    for( p = y1; p < y1 + xy->count; p++){
      printf("%f\n",*p);
    }
#endif
  }

#if 0 /* mag is already in Log scale ! いつから間違っていたんだろう... */
  /* ここでy1の値をLogにする */
  for( p = y1; p < y1+xy->count; p++){
    y = *p;
    if( y > 0 )
      yy = 20 * log10(y); /* dB! */
    else
      yy = 0;

    *p = yy; /* 値を置き換えてしまう */
  }
#endif
  if( use_drsp ){
    /* drspの時はフィルタしたほうが良い */
    y2 = (double*)malloc(sizeof(double) * xy->count );
    y2 = memcpy(y2,y1,sizeof(double)*xy->count );
    low_filter(xy->count,y2,y1);

    free( y2 );
  }

  return y1;
}

/*
 * peak計算
 */
struct xylist * find_peak( struct xylist* xy, double *y1, unsigned int span )
{
  double *buf,px,py,max;
  unsigned int i,j,found,idx[MAX_PEAK_NUM],maxid = 0,id;
  struct xylist* pxy;
  struct xy* d;

  double xdelta;

  /* koko de bunkai nou wo keisan */
  xdelta = xy->data[1].x - xy->data[0].x;
  /*  printf("%f\n",xdelta); */

  /* peak候補の検索 */
  buf = (double*)m_malloc(sizeof(double) * span);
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
      /* ここで後でのfitのために、idx<fit_width以下は弾く*/
      id = maxid + i;
      if( id >= fit_width && id < xy->count - fit_width ){
	/* 発見 */
	idx[found] = maxid + i;
	found++;
	i += (span-1); /* 発見したのでspan-1つ飛ばす */
      }
    }

    if( found >= MAX_PEAK_NUM )
      break; /*exit loop*/
  }

  pxy = create_xylist( found );

  if( fitting > 0 ){
    gsl_vector *vec;
    vec = gsl_vector_alloc( span );
    
    /* find fitted peak */
    d = pxy->data;
    for( i = 0; i < found ; i++,d++){
      id = idx[i] - fit_width ;
#if 0
      /* old routine (2010.01.09)*/
      for( j = 0; j < span ; j++){
	/* *(buf+j) = (xy->data + id + j)->y; */
	/* *(buf+j) = *(y1 + id +j); rinji */
	buf[j] = y1[ id + j ];
      }
      calc_peak( (vector)buf,span, &px,&py );
#else
      for( j = 0; j < span; j++ ){
	gsl_vector_set( vec, j, y1[ id+j ] );
      }
      peak_search( vec, 4, &px, &py ); /* polyfit.c */
#endif
      /* 20040915 なんとピーク周波数計算を今の今まで間違っていた! */
      /*  d->x = (xy->data + idx[i])->x + px; *//* 大間違い */
      d->x = (xy->data + idx[i])->x + px * xdelta;
      d->y = py;
    }

    gsl_vector_free( vec );
  }else{
    /* just copy original x and y1[idx[i]] */
    for( i = 0; i < found; i++ ){
      pxy->data[i].x = xy->data[ idx[i] ].x;
      pxy->data[i].y = y1[ idx[i] ];
    }
  }

  return pxy;
}

/*
 * 4,6,8倍音の平均から基本ピッチの周波数を推定する
 */
double guess_base_freq( struct xylist * pks )
{
  unsigned int n,m;
  double fm,ff;

  n = pks->count;
  if( n < 4 ){
    fm = pks->data[0].x;
    m = 1;
  }

  if( n >= 4 ){
    fm = pks->data[3].x/4;
    m = 1;
  }

  if( n >= 6 ){
    fm += pks->data[5].x/6;
    m = 2;
  }

  if( n >= 8 ){
    fm += pks->data[7].x/8;
    m = 3;
  }
  ff = nearest_eq_freq( fm / m, base_freq );

  return ff;
}


int main(int argc,char* argv[])
{
  char *filename,*ss;
  FILE *fout;
  struct xylist *xy,*peaks;
  double *y1,frq,cent,eqf,bfrq;
  unsigned int i,span;
  int oct;
  char nn[4];


  setlocale(LC_ALL,"");
  /* init out_name */
  strcpy(out_name,"");

  parse_opt(argc,argv);

  span = 2 * fit_width +1;

  /* read data */
  filename = argv[optind];
  xy = read_from_imp_file( filename );

  /* y値のベクトル計算 */
  y1 = make_y_data( xy, use_drsp );

  /* peak計算 */
  peaks = find_peak(xy,y1,span);

  /* outfileの準備 */
  if( strcmp( out_name, "-" ) == 0 ){
    fout = stdout;
  }else{
    /* parse_optの中でout_nameが指定されていない場合 */
    if( strlen(out_name) == 0 ){
      strcpy(out_name,filename);
      ss = strrchr(out_name,'.');
      if( ss == NULL ){
	strcat(out_name,".res");
      }else{
	strcpy(ss,".res");
      }
    }
    fout = fopen(out_name,"w");
    if( fout == NULL ){
      fprintf(stderr,"cant open file %s to write\n",out_name);
      exit(-1);
    }
  }

  bfrq = guess_base_freq( peaks );

  /* 出力 */
  fprintf(fout,"peaks of %s\n",filename);
  fprintf(fout,"%%No,NOTE,HEIKINRITU,FRQ,CENT,dB\n"); /* 日本語を使うとエンコード対応が必要になる */
  for( i = 0; i < peaks->count; i++ ){
    /* calculate each note name based on 440Hz */
    frq = peaks->data[i].x;
    eqf = nth_eq_freq( bfrq, i+1, base_freq );
    freq_to_note( eqf, base_freq, nn, &cent, &oct ); /* cent, oct : dummy */
    freq_to_cent( frq, eqf, &cent );

    fprintf(fout,"%d,%s,%f,%f,%f,%f\n", i+1,
	    nn,eqf,frq,cent,peaks->data[i].y );
  }

  fclose(fout);
  free(y1);
  dispose_xy( xy );
  dispose_xy( peaks );

  return 0;
}


