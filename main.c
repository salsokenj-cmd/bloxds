#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(r,g,b) (RGB15(r,g,b)|BIT(15))
#define SKY C(17,24,31)
#define GRASS C(8,22,8)
#define GRAY C(14,14,14)
#define DARK C(5,5,7)
#define RED C(31,6,4)
#define YEL C(31,28,4)
#define BLUE C(4,10,28)
#define GREEN C(6,28,8)
#define SKIN C(31,25,14)
#define WHITE C(31,31,31)
#define BROWN C(18,10,4)

static u16 buf[256*192], *vram;
static int coins=0, acc=0, owned=1, down, held;
static const char *accName[5]={"Nada","Gorra","Lentes","Audifonos","Corona"};
static const int accPrice[5]={0,20,40,60,100};

static void rect(int x,int y,int w,int h,u16 c){
  for(int j=y<0?0:y;j<y+h&&j<192;j++)
    for(int i=x<0?0:x;i<x+w&&i<256;i++) buf[j*256+i]=c;
}
/* avatar de 10x18 */
static void avatar(int x,int y){
  rect(x+2,y,6,6,SKIN); rect(x,y+6,10,7,BLUE);
  rect(x+1,y+13,3,5,DARK); rect(x+6,y+13,3,5,DARK);
  if(acc==1){rect(x+1,y-2,8,3,RED); rect(x+8,y,3,1,RED);}
  if(acc==2){rect(x+2,y+2,6,2,DARK);}
  if(acc==3){rect(x+1,y-1,8,1,DARK); rect(x,y,2,4,RED); rect(x+8,y,2,4,RED);}
  if(acc==4){rect(x+2,y-2,6,2,YEL); for(int i=2;i<8;i+=2) rect(x+i,y-4,1,2,YEL);}
}
static void frame(void){
  swiWaitForVBlank();
  DC_FlushRange(buf,sizeof(buf));
  dmaCopy(buf,vram,sizeof(buf));
  scanKeys(); down=keysDown(); held=keysHeld();
}
static int hit(int x,int y,int rx,int ry,int rw,int rh){
  return x<rx+rw && x+10>rx && y<ry+rh && y+18>ry;
}
static void walk(int *x,int *y,int s){
  if(held&KEY_LEFT)*x-=s;  if(held&KEY_RIGHT)*x+=s;
  if(held&KEY_UP)*y-=s;    if(held&KEY_DOWN)*y+=s;
  if(*x<0)*x=0; if(*x>246)*x=246; if(*y<0)*y=0; if(*y>174)*y=174;
}
static void title(const char *t,const char *help){
  consoleClear(); printf("== %s ==\n\n%s\n\nSTART: salir\n",t,help);
}
static void finish(const char *msg,int prize){
  coins+=prize; consoleClear();
  printf("%s\n\n+%d monedas (total %d)\n\nPulsa A\n",msg,prize,coins);
  do frame(); while(!(down&KEY_A));
}

static void tycoon(void){
  int x=120,y=90,money=0,pile=0,drops=1,t=0;
  title("TYCOON","Pisa VERDE: cobrar\nPisa AMARILLO: comprar maquina\nConsigue 5 maquinas");
  while(1){
    frame(); if(down&KEY_START) return;
    walk(&x,&y,2);
    if(++t%60==0) pile+=drops*5;
    if(hit(x,y,20,150,40,25)){money+=pile; pile=0;}
    int cost=drops*25;
    if(hit(x,y,196,150,40,25)&&money>=cost){money-=cost; drops++; x=120; y=90;}
    rect(0,0,256,192,GRASS);
    for(int i=0;i<drops;i++){rect(20+i*46,15,30,30,GRAY); rect(30+i*46,45+t%60,9,9,YEL);}
    rect(20,110,216,8,DARK);
    rect(20,150,40,25,GREEN); rect(196,150,40,25,YEL);
    avatar(x,y);
    if(t%15==0) printf("\x1b[10;0HPor cobrar: %d   \nDinero: %d   \nSiguiente: %d   \n",pile,money,drops*25);
    if(drops>=5){finish("Tycoon completado!",40); return;}
  }
}

/* plataformas: x,y,ancho */
static int physics(int *x,int *y,int *vy,const short p[][3],int n,int cam){
  int ground=0, old=*y+18;
  if(held&KEY_LEFT)*x-=2; if(held&KEY_RIGHT)*x+=2;
  *vy+=1; if(*vy>24)*vy=24;
  *y+=*vy/4;
  for(int i=0;i<n;i++)
    if(*vy>=0 && *x+10>p[i][0] && *x<p[i][0]+p[i][2] && old<=p[i][1] && *y+18>=p[i][1]){
      *y=p[i][1]-18; *vy=0; ground=1;
    }
  if(ground && (down&(KEY_A|KEY_B|KEY_UP))) *vy=-22;
  for(int i=0;i<n;i++) rect(p[i][0]-cam,p[i][1],p[i][2],8,BROWN);
  return ground;
}

static void disasters(void){
  static const short p[4][3]={{0,176,256},{30,140,60},{166,140,60},{96,105,64}};
  int x=120,y=150,vy=0,t=0,kind=rand()%2,mx[6],my[6];
  for(int i=0;i<6;i++){mx[i]=rand()%246; my[i]=-(rand()%200);}
  title("DESASTRES",kind?"INUNDACION! Sube alto\nA: saltar":"METEORITOS! Esquivalos\nA: saltar");
  while(1){
    frame(); if(down&KEY_START) return;
    t++; rect(0,0,256,192,SKY);
    physics(&x,&y,&vy,p,4,0);
    if(x<0)x=0; if(x>246)x=246;
    int dead=0;
    if(kind){
      int water=192-t/10; if(water<118) water=118;
      rect(0,water,256,192-water,BLUE);
      dead = y+14>water;
    } else for(int i=0;i<6;i++){
      my[i]+=2; if(my[i]>192){my[i]=-(rand()%80); mx[i]=rand()%246;}
      rect(mx[i],my[i],10,10,RED);
      if(hit(x,y,mx[i],my[i],10,10)) dead=1;
    }
    avatar(x,y);
    if(t%30==0) printf("\x1b[8;0HAguanta: %d s  \n",(1200-t)/60);
    if(dead){finish("Te atrapo el desastre",2); return;}
    if(t>=1200){finish("Sobreviviste!",30); return;}
  }
}

static void obby(void){
  static const short p[12][3]={{0,160,80},{105,150,35},{170,130,35},{235,110,30},
    {300,140,50},{385,120,25},{440,100,25},{495,130,40},{570,150,25},{625,125,25},{680,105,30},{745,140,80}};
  int x=20,y=140,vy=0,deaths=0,check=0;
  title("OBBY","A: saltar\nNo caigas en la lava\nLlega a la bandera");
  while(1){
    frame(); if(down&KEY_START) return;
    int cam=x-100; if(cam<0)cam=0;
    rect(0,0,256,192,SKY); rect(0,180,256,12,RED);
    int g=physics(&x,&y,&vy,p,12,cam);
    if(x<0)x=0;
    if(g && x>=300) check=1;
    rect(790-cam,100,3,40,DARK); rect(793-cam,100,16,11,GREEN);
    avatar(x-cam,y);
    if(y>170){deaths++; x=check?310:20; y=check?100:130; vy=0;}
    printf("\x1b[8;0HCaidas: %d  \n",deaths);
    if(x>785){finish("Obby superado!",30); return;}
  }
}

static void pizza(void){
  static const char *n[4]={"QUESO(A)","PEPPERONI(B)","PIMIENTO(X)","CHAMPINON(Y)"};
  static const int k[4]={KEY_A,KEY_B,KEY_X,KEY_Y};
  const u16 col[4]={YEL,RED,GREEN,GRAY};
  int done=0,pos=0,o[4],time=3600,redraw=1;
  for(int i=0;i<4;i++)o[i]=rand()%4;
  while(1){
    frame(); if(down&KEY_START) return;
    if(redraw){
      title("PIZZERIA","Pon los ingredientes en orden");
      printf("\nPedido %d/5:\n",done+1);
      for(int i=0;i<4;i++) printf("%s %s\n",i<pos?"[x]":"[ ]",n[o[i]]);
      redraw=0;
    }
    for(int i=0;i<4;i++) if(down&k[i]){
      if(i==o[pos]) pos++; else pos=0;
      redraw=1; break;
    }
    if(pos==4){done++; pos=0; for(int i=0;i<4;i++)o[i]=rand()%4;}
    if(done==5){finish("Turno terminado!",35); return;}
    if(--time<=0){finish("Se acabo el tiempo",done*4); return;}
    rect(0,0,256,192,BROWN); rect(68,36,120,120,SKIN); rect(76,44,104,104,RED);
    for(int i=0;i<pos;i++) for(int j=0;j<6;j++)
      rect(84+(j*37+i*23)%80,52+(j*29+i*41)%80,9,9,col[o[i]]);
    avatar(30,90); rect(0,4,time/15,6,GREEN);
  }
}

static void prison(void){
  static const short w[5][4]={{60,0,8,140},{125,50,8,142},{190,0,8,130},{60,140,30,8},{160,130,38,8}};
  int x=10,y=10,key=0,gy[3]={20,80,140},gv[3]={2,-2,2};
  const int gx[3]={90,160,220};
  title("ESCAPE","Evita guardias rojos\nToma la llave amarilla\ny ve a la puerta verde");
  while(1){
    frame(); if(down&KEY_START) return;
    int ox=x,oy=y; walk(&x,&y,2);
    for(int i=0;i<5;i++) if(hit(x,y,w[i][0],w[i][1],w[i][2],w[i][3])){x=ox;y=oy;}
    rect(0,0,256,192,GRAY);
    for(int i=0;i<5;i++) rect(w[i][0],w[i][1],w[i][2],w[i][3],DARK);
    if(!key){rect(90,170,12,6,YEL); if(hit(x,y,90,170,12,6))key=1;}
    rect(232,4,20,26,key?GREEN:BROWN);
    int caught=0;
    for(int i=0;i<3;i++){
      gy[i]+=gv[i]; if(gy[i]<0||gy[i]>172)gv[i]=-gv[i];
      rect(gx[i],gy[i],12,18,RED);
      if(hit(x,y,gx[i],gy[i],12,18)) caught=1;
    }
    avatar(x,y);
    if(caught){x=10;y=10;key=0;}
    if(key&&hit(x,y,232,4,20,26)){finish("Escapaste!",40); return;}
  }
}

int main(void){
  videoSetMode(MODE_5_2D); vramSetBankA(VRAM_A_MAIN_BG);
  int bg=bgInit(3,BgType_Bmp16,BgSize_B16_256x256,0,0);
  vram=bgGetGfxPtr(bg);
  consoleDemoInit();
  void (*game[5])(void)={tycoon,disasters,obby,pizza,prison};
  static const char *names[5]={"Tycoon","Desastres naturales","Obby","Pizzeria","Escape de la prision"};
  int sel=0,view=0,redraw=1,t=0;
  while(1){
    frame(); t++;
    if(down&KEY_UP){sel=(sel+4)%5; redraw=1;}
    if(down&KEY_DOWN){sel=(sel+1)%5; redraw=1;}
    if(down&KEY_LEFT){view=(view+4)%5; redraw=1;}
    if(down&KEY_RIGHT){view=(view+1)%5; redraw=1;}
    if((down&KEY_X) && !(owned&BIT(view)) && coins>=accPrice[view]){coins-=accPrice[view]; owned|=BIT(view); redraw=1;}
    if((down&KEY_X) && (owned&BIT(view))){acc=view; redraw=1;}
    if(down&KEY_A){srand(t); game[sel](); redraw=1;}
    if(redraw){
      consoleClear(); printf("=== BLOX DS ===\nMonedas: %d\n\n",coins);
      for(int i=0;i<5;i++) printf("%c %s\n",i==sel?'>':' ',names[i]);
      printf("\nA: jugar\n\nTIENDA (izq/der, X)\n< %s > %d\n%s\n",accName[view],accPrice[view],
        acc==view?"Puesto":(owned&BIT(view))?"X: usar":"X: comprar");
      redraw=0;
    }
    rect(0,0,256,192,SKY); rect(0,130,256,62,GRASS);
    int keep=acc; acc=view; avatar(123,112); acc=keep;
  }
}
