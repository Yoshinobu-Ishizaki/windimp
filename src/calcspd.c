/*
 * $Id: calcspd.c 6 2013-09-13 13:16:15Z yoshinobu $
 * Calculate Sond Pressure Distribution of given mensur and given frequency.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* #include <math.h> */
#include <getopt.h>

#include <complex.h>
#include <locale.h>
#include <glib.h>

#include "kutils.h"
#include "calcimp.h"
/* #include "../mensur/mensur.h" */
#include "xydata.h"
#include "zmensur.h"

/* data structure */
struct res_info {
  double freq;
  char note[4];
};

/* grobals */
static char prgname[] = "calcspd";

extern int optind;
extern int optopt;
extern char* optarg;

extern char filecomment[];
extern struct menlist* mensur_list;
extern struct varlist* variable_list;
extern double rho,rhoc0,c0;
/* fingdata* finglist = NULL; */

#define HOKAN_STEP 1.0    /* メンズール分割の距離(mm) */
#define DIVIDEWIDTH 0.1   /* インピーダンス計算上の分割幅(mm) */
#define TEMPERATURE 24.0  /* 温度 */
/* #define DUMPFACTOR 1.0  */

double hokan_step;
/* double dividing; */
/* double dumpfactor; */
double frequency;
double temperature;
int verbose_mode = 0;
int show_stair = 0;
int with_mensur = 0;
char* resp_path = NULL;
char* out_path = NULL;

static char *message[] = {
  "Usage : calcspd [OPTION]... \"file.men\"",
  " このプログラムは短いテーパー管の連続で楽器を近似し、",
  " 与えられた周波数での音圧分布(SPD)を計算する。",
  " メンズールは長い直線部などはhokan距離で分割して計算する",
  " Fletcher & Rossing による管壁損失を考慮した計算になっている。",
  /*及び" 独自のホーン関数による損失計算を含む", */
  "",
  " -h : show this message.",
  " -v : show version.",
  " -V : set verbose mode.",
  " -p X : メンズールを X mmで分割して計算する。指定しなければデフォルトの1 mmで分割する。",
  " -t T : 温度をT℃として計算する( デフォルトは24℃ )。",
  " -s : 径段差部の行を追加する(men2xyのメンズール出力に合わせるため)。",
  " -f frq : 音圧分布を計算する周波数をfrqとする。-rオプションを指定するとそちらが優先される。",
  " -r \"resp.res\" : 音圧分布を計算する周波数を\"resp.res\"ファイルから読み込む。",
  "    -rもしくは-fスイッチは指定必須。",
  " -m : メンズールをxy形式にしたデータ列を一緒に出力する(デフォルトはOFF)。",
  " -o \"outfile\" : 計算結果を\"outfile\"に書き出す。指定しなければ標準出力が使われる。",
  NULL
};

void initialize()
{
  frequency = 0.0;
  hokan_step = HOKAN_STEP;
  temperature = TEMPERATURE; /* defaults */
  /*     dumpfactor = DUMPFACTOR; */
}

int parse_opt( int argc,char** argv )
{
  int c;

  while( (c = getopt(argc,argv,"hvsf:p:t:Vr:o:m")) != EOF ){
    switch( c ){
    case 'h':
      usage(message);
      break;
    case 'f':
      frequency = atof( optarg );
      break;
    case 'p':
      hokan_step = atof( optarg );
      break;
    case 't':
      temperature = atof( optarg );
      break;
      /* case 'd':
	 dumpfactor = atof(optarg);
	 break;*/
    case 'v': /* show version and quit */
      show_version(prgname);
      break;
    case 's':
      show_stair = 1;
      break;
    case 'V':
      verbose_mode = 1;
      break;
    case 'm':
      with_mensur = 1;
      break;
    case 'o':
      out_path = optarg;
      break;
    case 'r':
      resp_path = optarg;
      break;
    case '?':
      fprintf(stderr,"unknown option %c\n",optopt);
      break;
    }
  }
  return 0;
}

/*
 * returns GPtrArray of struct res_info
 */
GPtrArray* read_resp( char* path )
{
  GPtrArray* ar;
  GIOChannel *ch;
  GError *er = NULL;
  GString *str;
  GIOStatus st;
  gchar **tokens;
  size_t i;
  struct res_info *rf;
  const gchar* charset;
  gchar* utfpath;
  gsize c1,c2;

  g_get_charset(&charset);
  utfpath = g_locale_to_utf8(path,-1,&c1,&c2,&er);

  ar = g_ptr_array_new();

  ch = g_io_channel_new_file( utfpath,"r",&er );
  /* how about setting charset */
  g_assert( ch != NULL );

  fprintf(stderr,"encoding:%s\n",g_io_channel_get_encoding(ch));
  g_io_channel_set_encoding(ch,charset,&er);

  str = g_string_sized_new( BUFSIZE );

  st = g_io_channel_read_line_string(ch,str,NULL,&er); /* first line */
  i = 0;
  while( (st = g_io_channel_read_line_string(ch,str,NULL,&er)) == G_IO_STATUS_NORMAL ){
    if( str->str[0] == CM_CHAR ) continue;

    /* split to No, Note, ETF, FRQ, CENT, dB */
    tokens = g_strsplit( str->str,",",-1);
    rf = g_new(struct res_info, 1);
    rf->freq = atof(tokens[3]);
    strcpy( rf->note, tokens[1] );
    g_ptr_array_add( ar,rf );
    g_strfreev(tokens);
    i++;
  }

  g_io_channel_unref( ch );
  g_string_free( str,TRUE );
  g_free(utfpath);

  return ar;
}

int main( int argc, char **argv )
{
  size_t i,j,n;
  char* in_name;
  FILE* fp;
  /* struct fbrlist *mensur; *//*,rev_men,mp;*/
  mensur* mensur;
  /* struct spdlist* spd; */
  double frq;
  GArray *prs;
  GPtrArray *prs_ar,*xy,*res;
  struct xy *xydata;
  struct res_info *rf;
  /**/

  setlocale(LC_ALL,"");

  initialize();

  /* arg 処理 */
  parse_opt( argc, argv );

  /* temp°の場合の定数値(m,kg単位) */
  c0 = 331.45 * sqrt(temperature / 273.16 + 1);
  rho = 1.2929 * ( 273.16 / (273.16 + temperature) );
  rhoc0 = rho * c0;

  in_name = argv[optind];
  mensur = read_mensur( in_name );
  hokan_step /= 1000.0; /* mm->m unit */
  divide_men( mensur, hokan_step );

#ifdef DEBUG
  print_men(mensur,"");
#endif

  prs_ar = g_ptr_array_new(); /* pressure data list array */
  if( resp_path != NULL ){
    /* read resp file */
    res = read_resp( resp_path );

    for( i = 0; i < res->len; i++ ){
      rf = (struct res_info*)g_ptr_array_index( res,i );
      frq = rf->freq;
      /*input_impedance( frq, mensur, 1, &z );
	prs = get_pressure( mensur, show_stair );*/
      prs = get_pressure_dist( frq, mensur, show_stair);/* new code */      
      g_ptr_array_add( prs_ar, prs );
    }
  }else{
    /* just calc for one freq */
    res = g_ptr_array_new();
    rf = g_new(struct res_info,1);
    rf->freq = frequency;
    strcpy( rf->note, "FRQ" );
    g_ptr_array_add( res, rf );

    /*
    input_impedance(frequency,mensur,1,&z);
    prs = get_pressure( mensur, show_stair );*/
    prs = get_pressure_dist( frequency, mensur, show_stair);/* new code */
    g_ptr_array_add( prs_ar, prs );
  }

  /* make mensur xy data */
  if( with_mensur ){
    xy = get_men_xy( mensur,show_stair );
  }

  /* output here */
  /*
    printf("#frequency = %f,mensur = %s\n",frequency,in_name);
    print_pressure(mensur,show_stair);*/
  if( out_path == NULL ){
    fp = stdout;
  }else{
    fp = fopen( out_path, "w" );
  }

  fprintf( fp, "SPD created from %s\n", in_name );

  /* sample text */
  if( with_mensur ){
    fprintf( fp, "%c L,D,CMT,", CM_CHAR );
  }else{
    fprintf( fp, "%c ", CM_CHAR );
  }
  for( i = 0; i < res->len; i++ ){
    rf = (struct res_info*)g_ptr_array_index( res, i );
    fprintf( fp,"%zu%s(%f),",i+1,rf->note,rf->freq );
  }
  fprintf( fp,"\n");

  /* data output */
  prs = (GArray*)g_ptr_array_index( prs_ar, 0 );
  n = prs->len;
  for( i = 0; i < n; i++ ){
    if( with_mensur ){
      xydata = (struct xy*)g_ptr_array_index( xy, i );
      fprintf( fp, "%f,%f,%s,", xydata->x, xydata->y, xydata->comment );
    }
    for( j = 0; j < prs_ar->len; j++ ){
      prs = (GArray*)g_ptr_array_index( prs_ar,j );
      fprintf( fp, "%f,", g_array_index( prs, double, i ) );
    }
    fprintf( fp, "\n" );
  }
  fclose( fp );

  /* dispose memory */
  if( with_mensur )
    g_ptr_array_free( xy, TRUE );
  g_ptr_array_free( prs_ar, TRUE );
  g_ptr_array_free( res, TRUE );

  return 0;
}


