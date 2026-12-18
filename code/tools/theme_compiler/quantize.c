/* Offline RGB565 quantizer. Each moving 2x2 tile has a temporal palette.
 * Seed fixed pixels first so the encoder never alters a stationary pixel. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t Color;
static int dist(Color a,Color b){
    int r=(a>>11)-(b>>11),g=((a>>5)&63)-((b>>5)&63),b0=(a&31)-(b&31);
    return 4*r*r+g*g+4*b0*b0;
}
void encode(const Color *tiles,int count,int frames,Color *pal,uint8_t *out){
    int n=4*frames;
    int *err=malloc(n*sizeof(int));
    if(!err)abort();
    for(int t=0;t<count;t++,tiles+=n,pal+=16){
        int fixed=0;
        for(int p=0;p<4;p++){
            int i=p+4;
            for(;i<n && tiles[i]==tiles[p];i+=4){}
            if(i>=n)pal[fixed++]=tiles[p];
        }
        for(int i=0;i<n;i++)err[i]=65536;
        for(int k=0;k<16;k++){
            int far=0;
            for(int i=0;i<n;i++){
                if(k){int e=dist(tiles[i],pal[k-1]);if(e<err[i])err[i]=e;}
                if(err[i]>err[far])far=i;
            }
            if(k>=fixed)pal[k]=tiles[far];
        }
        for(int iter=0;iter<=8;iter++){
            int sums[16][4]={{0}};
            for(int i=0;i<n;i++){
                int best=0,d=65536;
                Color v=tiles[i];
                for(int k=0;k<16;k++){
                    int e=dist(v,pal[k]);
                    if(e<d){d=e;best=k;if(!e)break;}
                }
                int *s=sums[best];
                s[0]+=v>>11;s[1]+=(v>>5)&63;s[2]+=v&31;s[3]++;
                if(iter==8)out[(i/4*count+t)*2+(i%4)/2]|=best<<(4*(i%2));
            }
            for(int k=fixed;k<16;k++){
                int *s=sums[k],m=s[3];
                if(m)pal[k]=(((s[0]+m/2)/m)<<11)|(((s[1]+m/2)/m)<<5)|((s[2]+m/2)/m);
            }
        }
    }
    free(err);
}
