#include <stdio.h>
#include <stdlib.h>

void (*func)( int i,int j );

void func0(int i, int j)
{
    printf("func0=i+j\n");
    printf("%d\n",i+j);
}

void func1(int i,int j)
{
    printf("func1 = i * j \n");
    printf("%d\n",i*j);
}

void funcn(int i, int j)
{
    printf("funcn = i<<j\n");
    printf("%d\n",i<<j);
}

int main( int argc,char* argv[])
{
    int c;

    if( argc < 2 ){
	perror("specify argv\n");
	exit(1);
    }else
	c = atoi(argv[1]);

    switch(c){
    case 0:
	func = func0;
	break;
    case 1:
	func = func1;
	break;
    default:
	func = funcn;
	break;
    }

    func(5,6);

    return 0;
}
