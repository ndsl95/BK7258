static void star_reading(int cx,const char *s,const char *unit){
 bool current=unit[0]=='A',valid=strcmp(s,"--")!=0;
 pixel accent=current?RGB(0x62e6ff):RGB(0xffcc54);
 pixel face=current?RGB(0xd3f8ff):RGB(0xffedb2);
 if(!valid)accent=face=RGB(0xb6c7d7);
 int size=25,width=0;
 do{
  int font=size>=21?22:16,adv=0;
  for(const char *q=s;*q;){
   const kf_glyph_t *g=lookup(font,nextchar(&q));
   if(g)adv+=g->adv;
  }
  width=adv*size/font;
  if(width<=87 || size==13)break;
  --size;
 }while(size>=13);
 // A soft ink wash follows the type, leaving the mountain visible.
 for(int j=-18;j<=18;j++)for(int i=-57;i<=57;i++){
  int opacity=20-i*i/160-j*j/16;
  if(opacity>0){
   pixel *d=dst+(263+j)*360+cx+i;
   *d=mix(*d,INK,opacity);
  }
 }
 text(cx-9,263,size,face,INK,s);
 text(cx+width/2+3,266,17,accent,INK,unit);
 if(current){
  for(int i=-6;i<=6;i++){
   int w=abs(i)<2?2:abs(i)<4?1:0;
   for(int j=-w;j<=w;j++)putpixel(180+j,277+i,GOLD);
   if(abs(i)<6)putpixel(180+i,277,GOLD);
  }
  disc(180,277,1,WHITE);
 }
}
