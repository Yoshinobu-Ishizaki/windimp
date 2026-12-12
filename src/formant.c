/*
 * $Id: formant.c 3 2013-08-03 07:37:16Z yoshinobu $
 * FORMANT
 * 指定されたWAV または AIFF ファイルを読込みFourier変換後、
 * 特定周波数の倍音のピークのみを取り出しそのLog値を出力する
 */

#ifndef lint
static char vcid[] = "$Id: formant.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

#include <stdio.h>
#include <string.h>
#include <fftw3.h>
#include <limits.h>
#include <getopt.h>
#include <math.h>

#include "kutils.h"
#include "sound.h"

extern int optind;
extern char *optarg;

static char* message[] = {
    "formant : usage",
    " formant [options] <file.wav>",
    "",
    "WAV または AIFF ファイルを読込みFFTした後,倍音ピークを取り出し出力する",
    "(Formantという名称は不適切?)",
    "<file.wav>は読込むファイルの名称",
    "Window関数はHanning固定。",
    "",
    "[options]",
    " -v : バージョン表示",
    " -h : このヘルプを表示",
    " -c ch : FFTの対象のチャンネルを指定。chは0(default)又は1。",
    "    ステレオでないファイルの場合この指定は無視される。",
    " -f frq : 周波数frqの倍音ピークを探す。必須",
    " -m max : ピーク探査の上限周波数を指定する。(default 24kHz)",
    " -r : 全ピークの和で相対化した値を出力する。",
    " -o name : 出力ファイル名を\"name\"に指定する",
    "    何も指示しなければ入力ファイルの拡張子(.wav など)を",
    "    _fmntx.csvに変更した名称を使う(xはchによって0or1)",
    NULL
};

/* globals */
char* in_name;
char out_name[256];
int channel = 0;
double freq = 0.0;
double max_freq = 24000.0;
int absolute = 1;

void parse_opt(int argc, char *argv[])
{
    int c;

    while( (c = getopt(argc,argv,"vhrc:f:m:o:")) != EOF ){
	switch(c){
	case 'v':
	    fprintf(stderr,"formant : %s\n",vcid);
	    exit(0);
	    break;
	case 'h':
	    usage(message);
	    break;
	case 'c':/* ch */
	    channel = atoi(optarg);
	    if( channel < 0 || channel > 1 ){
		fprintf(stderr,"channel must be 0 or 1, %d is invalid.\n",channel);
		fprintf(stderr,"channel was set to 0 automatically.\n");
		channel = 0;
	    }
	    break;
	case 'f': /* frequency set */
	    freq = atof(optarg);
	    break;
	case 'm': /* max freq to search */
	    max_freq = atof(optarg);
	    break;
	case 'r':
	    absolute = 0;
	    break;
	case 'o':
	    if( strlen(optarg) > 255 ){
		fprintf(stderr,"out_name %s is too long.\n",optarg);
		exit(255);
	    }
	    strcpy(out_name,optarg); /* length checked above */
	    break;
	}
    }
    in_name = argv[optind];

    if( freq <= 0.0 ){
	fprintf(stderr,"invalid frequency %f. You must specify positive freq by -f \"freq\".",freq);
	exit(255);
    }
}

int main( int argc, char* argv[])
{
    unsigned long i,j,maxi,id,ip;
    unsigned long data_num,psp_num;
    unsigned int haba;
    FILE *infile,*outfile;
    int16 *snd_buff;
    double *snd_data;
    fftw_complex *fft;
    fftw_plan plan;
    double p,*psp,*peakp,*peakf,re,im,f_step,sf,oa,oa2;
    char *s,snd_header[1024];
    SoundInfo chunk;

    out_name[0]='\0'; /* initialize */

    parse_opt(argc,argv);
    
    /* データ読込み */
    infile = fopen(in_name,"rb");
    if( infile == NULL ){
	fprintf(stderr,"cannot open %s\n",in_name);
	exit(255);
    }
    snd_buff = read_sound(infile,&chunk,snd_header);
    fclose(infile);
    
    /* データ点数を2の冪に切り上げる */
    j = chunk.numSampleFrames;
    i = 0;
    while( j > 0 ){
	j >>= 1;
	i++;
    }
    data_num = 1 << i;

    /* 指定チャンネルのデータのみ取り出す */
    snd_data = m_calloc(data_num, sizeof(double));
    if( chunk.numChannels == 1 ){
    for( i = 0; i < chunk.numSampleFrames; i++){
        snd_data[i] = (double)snd_buff[i] / (-SHRT_MIN);
    }
    }else if( chunk.numChannels == 2 ){
	if( channel == 0 ){
        for( i = 0; i < chunk.numSampleFrames ; i++){
        snd_data[i] = (double)snd_buff[2*i] / (-SHRT_MIN);
        }
	}else{
        for( i = 0; i < chunk.numSampleFrames ; i++){
        snd_data[i] = (double)snd_buff[2*i+1] / (-SHRT_MIN);
        }
	}
    }
    free( snd_buff );
    /* FFT準備 */
    /* complex output size is data_num/2 + 1 */
    fft = fftw_malloc( sizeof(fftw_complex) * (data_num/2 + 1) );

    plan = fftw_plan_dft_r2c_1d((int)data_num, snd_data, fft, FFTW_ESTIMATE);
    /* power spectram */
    psp_num = data_num/2 + 1;
    psp = m_malloc( sizeof(double)* psp_num );

    hanning( data_num,snd_data );
        
    /* FFT */
    sf = 1/(double)(data_num);
    fftw_execute(plan);
    for( j = 0; j < psp_num ; j++){
        re = fft[j][0];
        im = fft[j][1];
        psp[j] = sf * sqrt(re*re + im*im);
    }
    
    f_step = (double)chunk.sampleRate/data_num;

    /* peak search */
    if( chunk.sampleRate < max_freq * 2 )
	max_freq = chunk.sampleRate / 2;

    maxi = max_freq / freq;
    peakf = (double*)m_malloc( (maxi-1) * sizeof(double) );
    peakp = (double*)m_malloc( (maxi-1) * sizeof(double) );
    
    haba = freq/f_step/8;
    for( i = 1; i < maxi; i++){
	if( i == 1 )
	    id = freq / f_step;
	else
	    id = peakf[0] * i / f_step;

	p = 0.0;
	ip = id; /* no bin above 0: keep the centre (ip was uninitialised) */
	for( j = id -haba; j <= id +haba; j++){
	    if( psp[j] > p ){
		p = psp[j];
		ip = j;
	    }
	}
	peakf[i-1] = ip * f_step;
	peakp[i-1] = p;
    }

    /* O.A.計算 */
    /* oa^2 = sum( p^2[i] ) */
    oa2 = 0.0;
    for( i = 0; i < maxi-1; i++){
	oa2 += pow(peakp[i],2.0);
    }
    oa = sqrt(oa2);

    /* データ相対化 */
    if( !absolute ){
	if( oa > 0.0 ){
	    for( i = 0; i < maxi-1; i++){
		peakp[i] /= oa;
	    }
	}
    }

    /* データ書き出し */
    if( strlen(out_name) == 0 ){
	strcpy(out_name,in_name);
	/* replace the extension (if any) of the input name */
	s = strrchr(out_name,'.');
	if( s != NULL && strchr(s,'/') == NULL && strchr(s,'\\') == NULL )
	    *s = '\0';
	sprintf(out_name+strlen(out_name),"_fmnt%d.csv",channel);
    }
    outfile = fopen(out_name,"w");
    if( outfile == NULL ){
	fprintf(stderr,"cannot open %s\n",out_name);
	exit(255);
    }

    fprintf(outfile,"No.,frq,dB\n");
    for( i = 0; i < maxi-1; i++){
	fprintf(outfile,"%ld,%f,%f\n",i+1,peakf[i],20*log10(peakp[i]) );
    }
    fprintf(outfile,"O.A.,,%f\n",20*log10(oa) );

    return 0;
}


