/*
 * $Id: sfft.c 3 2013-08-03 07:37:16Z yoshinobu $
 * WAV または AIFF ファイルを読込みショートフーリエ変換を行い、
 * 結果をCSV形式で出力する
 *
 * Mathematicaによる計算とFFT後のスケーリングを除き一致することを確認済み
 * Mmaの方が定義として1/sqrt(data_len)が掛かっている
 * こちらは1/(data_len)でないとデータ長が異なったときの値が
 * その都度変化してしまう
 */

#ifndef lint
static char vcid[] = "$Id: sfft.c 3 2013-08-03 07:37:16Z yoshinobu $";
#endif /* lint */

#include "kutils.h"
#include "sound.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <math.h>
#include <getopt.h>

#include <fftw3.h>

extern int optind;
extern char *optarg;

/* globals */
int verbose = 0;
int channel = 0;
long frame_num = 2048;
char out_name[256];
char *in_name;
char snd_header[1024];
int16 *snd_data;
SoundInfo chunk;

static char *message[] = {
    "sfft : usage",
    " sfft [options] <file.wav>",
    "",
    " WAV または AIFF ファイルを読込みショートタイムフーリエ変換し,",
    " そのパワースペクトルのLog値をCSV形式で出力する。",
    " <file.wav>は読込むファイルの名称",
    "",
    "[options]",
    " -v : バージョン表示",
    " -h : このヘルプを表示",
    " -V : 詳細なエラーメッセージを表示する",
    " -c ch : SFFTの対象のチャンネルを指定。chは0(default)又は1。",
    "    ステレオでないファイルの場合この指定は無視される。",
    " -n num : SFFTの1区間当たりのデータ数を指定する。",
    "    defaultは2048(44.1kHzサンプリングで50ms分)。",
    "    -1を指定すると区間分割をしない。",
    "",
    " -o name : 出力ファイル名を\"name\"に指定する",
    "    何も指示しなければ入力ファイルの拡張子(.wav など)を",
    "    _sfftx.csvに変更した名称を使う(xはchに応じて0or1)",
    "Window関数はHanning固定。",
    NULL
};

void parse_opt( int argc, char* argv[])
{
    int c;

    while( (c = getopt(argc,argv,"vhVc:n:o:")) != EOF ){
	switch(c){
	case 'v':
	    fprintf(stderr,"sfft : %s\n",vcid);
	    exit(0);
	    break;
	case 'h':
	    usage(message);
	    break;
	case 'V':
	    verbose = 1;
	    break;
	case 'c':/* ch */
	    channel = atoi(optarg);
	    if( channel < 0 || channel > 1 ){
		fprintf(stderr,"channel must be 0 or 1, %d is invalid.\n",channel);
		fprintf(stderr,"channel was set to 0 automatically.\n");
		channel = 0;
	    }
	    break;
	case 'n': /* frame num set */
	    frame_num = atol(optarg);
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
}

int main( int argc, char* argv[])
{
    unsigned long i,j;
    unsigned int frames,psp_num,id;
    FILE *infile,*outfile;
    int16 *snd_buff;
	double *buff;
	fftw_complex *fft;
	fftw_plan plan;
    double *psp,oa,re,im,t_step,f_step;
    double sf;/* scaling factor for FFT */
    char *s;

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
    
    /* 指定チャンネルのデータのみ取り出す */
    if( frame_num == -1 )
	frame_num = chunk.numSampleFrames;

    frames = chunk.numSampleFrames / frame_num + 1 ;
    if( chunk.numSampleFrames % frame_num == 0 )
	frames--;
    snd_data = (int16*)m_calloc(frames*frame_num,sizeof(int16) );

    if( chunk.numChannels == 1 ){
	memcpy(snd_data,snd_buff,sizeof(int16)*chunk.numSampleFrames);
    }else if( chunk.numChannels == 2 ){
	if( channel == 0 ){
	    for( i = 0; i < chunk.numSampleFrames ; i++){
		snd_data[i] = snd_buff[2*i];
	    }
	}else{
	    for( i = 0; i < chunk.numSampleFrames ; i++){
		snd_data[i] = snd_buff[2*i+1];
	    }
	}
    }
    free( snd_buff );

    /* FFT準備 */
	buff = m_malloc( sizeof(double) * frame_num );
	/* FFTW3 complex output length for r2c is frame_num/2 + 1 */
	fft = fftw_malloc( sizeof(fftw_complex) * (frame_num/2 + 1) );

	/* plan: real to complex 1D transform */
	plan = fftw_plan_dft_r2c_1d((int)frame_num, buff, fft, FFTW_ESTIMATE);
    /* power spectram */
    psp_num = frame_num/2 + 1;
    psp = m_malloc( sizeof(double)* psp_num *frames);
    
    /* FRAME毎にShort FFTを実行 */
    for( i = 0; i < frames; i++){
	id = i * frame_num;
	
	for( j = 0; j < frame_num; j++){
	    /* スケーリングする。SHRT_MIN = -32768でスケールするのは
	       Mathematicaと同じやり方*/
	    buff[j] = (double)snd_data[ id+j ] / (-SHRT_MIN);
	}
	hanning( frame_num,buff);
        
		/* FFT */
		sf = 1/(double)(frame_num);
		fftw_execute(plan);
		for( j = 0; j < psp_num ; j++){
			re = fft[j][0];
			im = fft[j][1];
			psp[ i*psp_num +j ] = sf * sqrt(re*re + im*im);
		}
#if 0
	for( j = 0; j < psp_num; j++){
	    printf("%f,",psp[ i*psp_num+j ]);
	}
	printf("\n");
#endif

    }/* repeat 'i' to next frame */
    
    /* OK, printing */
    t_step = (double)frame_num / chunk.sampleRate;
    f_step = 1/t_step;
    
    if( strlen(out_name) == 0 ){
	strcpy(out_name,in_name);
	/* replace the extension (if any) of the input name */
	s = strrchr(out_name,'.');
	if( s != NULL && strchr(s,'/') == NULL && strchr(s,'\\') == NULL )
	    *s = '\0';
	sprintf(out_name+strlen(out_name),"_sfft%d.csv",channel);
    }
    outfile = fopen(out_name,"w");
    if( outfile == NULL ){
	fprintf(stderr,"cannot open %s\n",out_name);
	exit(255);
    }
    
    /* info */
    fprintf(outfile,"channel,%d\n",channel);
    fprintf(outfile,"rate,%f\n",chunk.sampleRate);
    fprintf(outfile,"\n");
    
    fprintf(outfile,"frames");
    for( i = 0; i < frames; i++){
	fprintf(outfile,",%ld",i);
    }
    fprintf(outfile,"\n");
    
    fprintf(outfile,"frq/time");
    for( i = 0; i < frames; i++){
	fprintf(outfile,",%fs",t_step*(double)i);
    }
    fprintf(outfile,"\n");
    
    for( j = 0; j < psp_num; j++){
	fprintf(outfile,"%f",f_step * (double)j);
	for( i = 0; i < frames; i++){
	    if( psp[i*psp_num + j] > 0.0 )
		fprintf(outfile,",%f",20*log10( psp[i*psp_num + j] ) );
	    else{
		fprintf(outfile,","); /* skip */
		if( verbose )
		    fprintf(stderr,"psp[%lu,%lu] is %f\n",i,j,psp[i*psp_num+j]);
	    }
	}
	fprintf(outfile,"\n");
    }
    
    fprintf(outfile,"O.A.");
    for( i = 0; i < frames; i++){
	oa = 0.0;
	id = i*psp_num;
	for( j = 0; j < psp_num; j++){
	    oa += psp[ id + j];
	}
	if( oa > 0.0 )
	    fprintf(outfile,",%f",20 * log10(oa));
	else{
	    fprintf(outfile,",");
	    if( verbose )
		fprintf(stderr,"oa is %f\n",oa);
	}
    }
    fprintf(outfile,"\n");
    
    fclose(outfile);

    return 0;
}


