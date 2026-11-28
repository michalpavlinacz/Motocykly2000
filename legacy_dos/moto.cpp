/*           program motocykly 2000
	       vytvoren 18.5.2000-

*/
#include <stdio.h>
#include <dos.h>
#include <conio.h>
#include <graphics.h>
#include <STDLIB.H>
#include <STRING.H>
#include <math.H>
#include <time.H>
#include <dir.h>
#include <CTYPE.H>

#define AX rg.x.ax
#define BX rg.x.bx
#define CX rg.x.cx
#define DX rg.x.dx
#define INT int86 (0x33, &rg, &rg)
#define VX 40
#define VY 20
#define V2X 250
#define PT 150

void sporic(int poc_bodu,int z,int posun);
int  opengraph(int gdriver,int gmode,char *cesta);
char *current_directory(char *path);
int  delete_file(char near *filename);
void pridani_motocyklu(char *dir);
int  menu(char *typ);
int  podmenu(char *typ);
int  start (char *typ);
void demo();
void zmena_moto(char *znacka,int zmena,char *typ);
void nullzaenter(char *retezec);

int  reset(int *number_of_button);
void en();
void dis();
void rangex(int min_x, int max_x);
void rangey(int min_y, int max_y);
void locate(int x, int y);
void sensitive(int sen_x, int sen_y);
int  status(int button_mask, int *x,int *y);

void Setvgapalette(unsigned char  *palbmp);
int  zobraz_bmp(char *soubor,int sur_x,int sur_y);
/**************************************************************************/
/**********************hlavni program**************************************/
/**************************************************************************/
int main(/*int argc, char *argv[]*/)
{
 char typ[50];
 int v,u;
 char curdir[MAXPATH];
 current_directory(curdir);
 if (opengraph(VGA,VGAHI,curdir)==EOF)
   return EOF;
 en();
 dis();
 //start("C:\\moto\\f6c.dat");

 demo();
 do
 {
   v=menu(typ);
   dis();
   if (v==7)
     pridani_motocyklu(curdir);
   if (v==1)
     break;
   if (v==EOF)
   {
     sound(900);delay(40);sound(800);delay(35);
     sound(600);delay(30);sound(500);delay(30);
     nosound();getch();continue;
   }
   if (v==3)
   {
      if(random(3)!=2)
	sporic(3,8,1);
      else
      {
      cleardevice();
      if(random(2)!=1)
       zobraz_bmp("130rs.bmp",0,0);
      else
       zobraz_bmp("996.bmp",20,40);
      getch();
     }
     continue;
   }
   do
   {
     if (v==0)
     {
       u=podmenu(typ);
       dis();
       if (u==0)
	 u=5;
       if (u==EOF)
       {
	 printf("\nChyba v datech");
	 getch();
	 u=5;
       }
       if (u==1)
	 start(typ);
     }
     else
       u=5;
   }
   while(u!=5);
 }
 while (1);   // */
 /*cleardevice();
 settextstyle(3,0,4);
 outtextxy(100,100,"200 z mesta, 300 z m¡sta.");
 //delay(1500); */

 closegraph();
 dis();
 return 0;
}
/*********************************************************************/
/*-------------------------------------------------------------------*/
/*********************************************************************/
void Setvgapalette(unsigned char  *palbmp)
/* Nacita aktualnu paletu a potom ju zmeni. Nastavi paletu z pola 'p',  */
/* ktore je polom 16 farieb RGB zloziek farby.                                    */
{
  struct palettetype pal;
  int i,j=0,r=0;
  unsigned char p[3*256]; /* paleta VGA  */

 for( i = 0; i < 16*4; i += 4 )    /* paleta v BMP je v poradi BGR      */
 { p[r++] = palbmp[i+2];      /* preto vymeni zlozky B a R         */
   p[r++] = palbmp[i+1];
   p[r++] = palbmp[i];
 }
  getpalette(&pal);         /* zisti default (prednastavenu) paletu     */
  j=0;
  for(i=0;i<pal.size;i++)   /* nastav VGA paletu 6.bitu, preto posun   */
   { setrgbpalette(pal.colors[i],p[j]>>2,p[j+1]>>2,p[j+2]>>2);
     j+=3;                  /* prechod na dalsi trojci RGB            */
   }
}


int zobraz_bmp(char *soubor,int sur_x,int sur_y)
/* Zobrazi .BMP obrazek zo souboru <soubor> na pozici <sur_x>,<sur_y>    */
/* Zaroven se nastavi paleta. Vraci EOF kdyz byla chyba, jinak NULL       */
{

  typedef struct {
	char password1;	    /* Nastavene na 'B'                         */
	char password2;	    /* Nastavene na 'M'                         */
	long file_size;     /* Velkost suboru s obrazkom                */
	int reserved1;      /* Reserved1, nastavene na 0                */
	int reserved2;      /* Reserved2, nastavene na 0                */
	long int OffsetBits;/* Offset (posuvacie) bity                  */
	  } BMP_FILE_HEADER;

typedef struct {
	long biSize;	    /* Urcuje velkost BMP_INFO_HEADRA           */
	long sirka;
	long vyska;
	int  planes;
	int  BitCount;	    /* Pocet bitov na farbu pixelu: 8=256farieb */
	long compresion;    /* typ kompresie                            */
	long sizeImage;	    /* Velkost obrazka v bytoch                 */
	long X_Resolution;  /* Velkost obrazovky v pixeloch X-os        */
	long Y_Resolution;  /* Velkost obrazovky v pixeloch Y-os        */
	long ColorUsed;	    /* Pole pouzitych farieb, ak 0 -> vsetky    */
	long ColImportant;  /* Pole zakladnych farieb pre dany obrazok  */
       } BMP_INFO_HEADER;
typedef struct{
    char rgbBlue;           /* modra                                    */
    char rgbGreen;          /* cervena                                  */
    char rgbRed;            /* zelena                                   */
    char rgbReserved;       /* 0                                        */
       }  TRGBQuad;         /* struktura palety                         */


BMP_FILE_HEADER BMP_F_H;    /* hlavicka BMP FILE HEADER                 */
BMP_INFO_HEADER BMP_I_H;    /* hlavicka BMP INFO HEADER                 */

  void Setvgapalette(unsigned char  *p);
  int  c;                      /* pre citanie z otvoreneho souboru       */
  int  x,y;                    /* suradnice vykreslenia                 */
 // int  i,r;                    /* pomocne premenne                      */
  unsigned char palbmp[4*16];  /* paleta BMP                            */
  long  Sirka;                 /* skutocna sirka obrazku v BMP          */
  FILE *fbmp;                  /* smernik na soubor s BMP                */


/* test na moznost otvorenia specifikovaneho souboru                     */
 if( ( fbmp = fopen(soubor, "rb") ) == NULL )
  {
   printf("Nelze otevrit soubor: %s",soubor);
   return(EOF);
  }

/* citanie hlaviciek z BMP souboru                                       */
 fread(&BMP_F_H, sizeof(BMP_FILE_HEADER), 1, fbmp);
 fread(&BMP_I_H, sizeof(BMP_INFO_HEADER), 1, fbmp);

/* testy na spravnost BMP souboru                                        */
 if( BMP_F_H.password1 != 'B' || BMP_F_H.password2 != 'M')
  {printf("Soubor %s neobsahuje BMP obrazek.", soubor);
   fclose(fbmp);
   return(EOF);
  }

/* Toto odblokujte ak budete chciet zobrazit aj informacie o .BMP soubore*/
/*  printf("Velkost_s£boru .......%ld\n",BMP_F_H.file_size);
  printf("Posun_s£boru .........%ld\n",BMP_F_H.OffsetBits);
  printf("Velkost_hlavicky .....%ld\n",BMP_I_H.biSize);
  printf("Sirka ................%ld\n",BMP_I_H.sirka);
  printf("Vyska ................%ld\n",BMP_I_H.vyska);
  printf("P. rovin .............%d\n",BMP_I_H.planes);
  printf("Bitov na pixel .......%d\n",BMP_I_H.BitCount);
  printf("Kompresia ............%ld\n",BMP_I_H.compresion);
  printf("Velkost obrazka ......%ld\n",BMP_I_H.sizeImage);
  printf("Velkost X ............%ld\n",BMP_I_H.X_Resolution);
  printf("Velkost Y ............%ld\n",BMP_I_H.Y_Resolution);
  printf("Pouzite farby.........%ld\n",BMP_I_H.ColorUsed);
  printf("Pole_farieb ..........%ld\n",BMP_I_H.ColImportant);
  getch();
*/

/* Citanie 16 farebnej palety farieb z BMP                              */
 fread(palbmp, 16*4, 1, fbmp);     /* precitanie palety zo souboru       */

 /*  ziskani palety
 FILE *fx;
 fx=fopen("16bmp.pal","wb");
 fwrite(palbmp,16*4,1,fx);
 fclose(fx);*/
 Setvgapalette(palbmp);            /* nastavi paletu                    */
 //Setvgapalette(palvga);

 fseek(fbmp,BMP_F_H.OffsetBits,SEEK_SET); /* presun sa na udaje obrazku */

/* Prepocet sirky bitmapy, pretoze musi byt zaokruhlena na 32           */
 Sirka = (((BMP_I_H.sirka*BMP_I_H.BitCount)+31)/ 32)*8;

 for(y=(BMP_I_H.vyska-1);y>=0;y --)
  for(x=0;x<Sirka;x +=2)
   { c=getc(fbmp);
     if(x<BMP_I_H.sirka-1)            /* zobrazia sa iba pouzite body   */
/* samotne vykreslenie pixlov na obrazovku                              */
       { putpixel(x+sur_x  ,y+sur_y, (c & 0xF0)>>4);
	 putpixel(x+sur_x+1,y+sur_y,  c & 0x0F    );
       }
  }
 fclose(fbmp);
 return(NULL);
}

int reset(int *number_of_button)
{
				union REGS rg; /* Reset genius mouse driver */
				AX = 0; /* a zjisteni poctu tlacitek */
				INT; /* zjisteni zda je driver instalovany */
				*number_of_button = BX;
				return AX;
}

/*-----------------------------------*/
/* Povoleni zobrazeni cursora mysi */
void en()
{
			 union REGS rg;

			 AX = 1; /* funkce c. 1 */
			 INT;
}
/*-----------------------------*/
/* Zakaz zobrazeni cursora mysi */
void dis()
{
			 union REGS rg;

			 AX = 2; /* funce c. 2 */
			 INT;
}

/*------------------------------------------*/
/* Nastaveni rozsahu pohybu cursora v x-ove ose */
void rangex(int min_x, int max_x)
{
			 union REGS rg;

			 CX = min_x;
			 DX = max_x;
			 AX = 7; /* funkce c. 7 */
			 INT;
}

/*------------------------------------------*/
/* Nastaveni rozsahu pohybu cursora v y-ove ose */
void rangey(int min_y, int max_y)
{
			 union REGS rg;

			 CX = min_y;
			 DX = max_y;
			 AX = 8; /* funkce c. 8 */
			 INT;
}

/*------------------------------*/
/* Nastaveni polohy cursora mysi */
void locate(int x, int y)
{
			 union REGS rg;

			 CX = x;
			 DX = y;
			 AX = 4; /* funkce c. 4 */
			 INT;
}

/*-------------------------------*/
/* Nastaveni citlivosti pohybu mysi */
void sensitive(int sen_x, int sen_y)
{
			 union REGS rg;

			 CX = sen_x;
			 DX = sen_y;
			 AX = 15; /* funkce c. 15 */
			 INT;
}

/*----------------------------------------------*/
/* Citani stavu mysi, t.j. polohy kursora a stlaceni tlacidiel */
int status(int button_mask, int *x,int *y)
{
			union REGS rg;

			AX = 3; /* funkce c. 3 */
			BX = button_mask; /* bitova maska tlacidiel */
			INT;
			*x = CX; /* aktualni souradnice x */
			*y = DX; /* aktualni souradnice y */

			return BX;
}
//--------------------------------------------------------------------------------------
void demo()
{
 if ((getgraphmode()) != VGAMED)
   setgraphmode(VGAMED);
 int stranka=0,n,i,x;
 char soubor[10]="1dem.bmp";
 en();dis();
 settextstyle(3,0,6);
 for(n=1;n<=4;n++)
 {
   if (kbhit()!=0)
     break;
   if (stranka==0)
     stranka=1;
   else
     stranka=0;
   setactivepage(stranka);
   cleardevice();
   soubor[0]=n+48;
   zobraz_bmp(soubor,170,70);
   settextstyle(3,0,4);
   outtextxy(120,15,"Chcete slintat ,nebo jezdit?..");
   settextstyle(3,0,6);
   outtextxy(125,270,"Motocykly 2000");

   if (kbhit()!=0)
     break;

   setvisualpage(stranka);
   for(i=1;i<=50;i++)
   {
   sound(500/10);
   delay(6);
   sound(500/103+random(100));
   delay(6);
   if (status(3,&x,&x)==1)
     {
      nosound();
      return;
     }
   }
 }
delay(500);
nosound();
}
//------------------------------------------------------------------
/*---------------------------------------------------------------------*/
int opengraph(int gdriver,int gmode,char *cesta)
{
 int grchyba;
 initgraph(&gdriver,&gmode,cesta);
 grchyba=graphresult();
 if (grchyba != grOk)
 {
    printf("Chyba grafiky: %s\n",grapherrormsg(grchyba));
    getch();
    return EOF;
 }
 return 0;
}

/*----------------------------------------------------------------------*/
char *current_directory(char *path)
{
   strcpy(path, "X:\\");      /* fill string with form of response: X:\ */
   path[0] = 'A' + getdisk();    /* replace X with current drive letter */
   getcurdir(0, path+3);  /* fill rest of string with current directory */
   return(path);
}

/*---------------------------------------------------------------------*/

/* deletes file name; returns 0 on success, nonzero on failure */
int delete_file(char near *filename)
{
   union REGS regs;
   int ret;
   regs.h.ah = 0x41;
/* delete file */
   regs.x.dx = (unsigned) filename;
   ret = intdos(&regs, &regs);

   /* if carry flag is set, there was an error */
   return(regs.x.cflag ? ret : 0);
}
//////////////////////////pridani motocyklu/////////////////////////////////////////////////
void pridani_motocyklu(char *dir)
{
  FILE *fw,*fr;
  int x,v,c,poc_p,c_ot,max_ot,typ_m,vel_kola,n=0,vizual,sirka,vyska,delka;
  float prim_p,sek_p;
  float *prevod;
  char znacka[25],typ[25],typs[15],pom[25],cesta[50],zn[15],moto[15],name[15];
  int b=0,z=0,done,err,p=0;
  struct ffblk ffblk;

  sound(1000);
  delay(100);
  nosound();
  restorecrtmode();


do
{
  x=0;
  c=0;
  printf("\r\n\
  1) Pridani motocyklu.\r\n\
  2) Upraveni motocyklu.\r\n\
  3) Odebrani motocyklu.\r\n\
  4) Konec.\r\n\r\n");

  v=0;
  do
  {
    printf("Volba: ");
    scanf("%d",&v);
    if ((v==1)||(v==2)||(v==3)||(v==4))
      break;
    //if (v==0)
    else
      getchar();
  }
  while (1);
  if (v==1)
  {
    printf("\nZadej znacku motocyklu (napr. Honda,max 8 znaku,bez mezer):\n");
    scanf("%s",znacka);
    printf("Zadej typ motocyklu (napr. CBR 600 F,max 20 znaku)):\n");
    while ((c = getchar()) != '\n');
      gets(typ);
    printf("Zadej typ motocyklu (napr. CBR600F,max 8 znaku,bez mezer):\n");
    scanf("%s",typs);
    printf("Zadej primarni prevod (napr. 2.65,pokud znas celkove prevody zadej 1.00):\n");
    scanf("%f",&prim_p);
    printf("Zadej sekundarni prevod (pokud znas celkove prevody zadej 1.00):\n");
    scanf("%f",&sek_p);
    printf("Zadej pocet prevodu:\n");
    scanf("%d",&poc_p);
    prevod=(float *) malloc(poc_p * sizeof(float));
    for (n=0;n<=(poc_p-1);n++)
    {
      printf("Zadej prevod cislo %d.: ",n+1);
      scanf("%f",&prevod[n]);
    }
    printf("Zadej cervene otacky (kdyz nevite napiste maximalni):\n");
    scanf("%d",&c_ot);
    printf("Zadej maximalni otacky:\n");
    scanf("%d",&max_ot);
    printf("Zadej typ motocyklu (1=Choper,2=Silnice,3=Cross):\n");
    scanf("%d",&vizual);
    printf("Zadej sirku zadni pneumatiky v mm:\n");
    scanf("%d",&sirka);
    printf("Zadej vysku zadni pneu v procentech:\n");
    scanf("%d",&vyska);
    printf("Zadej velikost zadniho rafku v palcich:\n");
    scanf("%d",&vel_kola);
    x=0;
    c=0;

    do
    {
      if (c=='\n')
	x=1;
      else
	x=0;
      if (x==0)
	printf("Chcete tyto informace ulozit [A/N]:");
      c=getchar();
      if ((c=='A')||(c=='a')||(c=='n')||(c=='N'))
	break;
      else
	x=1;
    }
    while (1);
    if ((c=='A')||(c=='a'))
    {
      strcpy(cesta,typs);
      strcat(cesta,".dat");
      fw = fopen(cesta, "w");
      fprintf(fw,"%s\n",znacka);
      fprintf(fw,"%s\n",typ);
      fprintf(fw,"%f\n",prim_p);
      fprintf(fw,"%f\n",sek_p);
      fprintf(fw,"%d\n",poc_p);
      for(n=0;n<=(poc_p-1);n++)
	fprintf(fw,"%f\n",prevod[n]);
      fprintf(fw,"%d\n",c_ot);
      fprintf(fw,"%d\n",max_ot);
      fprintf(fw,"%d\n",vizual);
      fprintf(fw,"%d\n",sirka);
      fprintf(fw,"%d\n",vyska);
      fprintf(fw,"%d\n",vel_kola);
      fclose(fw);
      strcpy(cesta,"znacky.ini");
      b=0;
      fr=fopen(cesta,"r");
      strcpy(pom,znacka);
      delka=(strlen(pom));
      for(n=0;n<=delka;n++)
	pom[n]=toupper(pom[n]);
      x=0;
      while ( (fgets(zn,20,fr)) != NULL)
      {
	x++;
	nullzaenter(zn);
	delka=(strlen(zn));
	for(n=0;n<=delka;n++)
	  zn[n]=toupper(zn[n]);
	if ((strcmp(pom,zn))==0)
	  b=1;
      }
      fclose(fr);
      if (b==0)
      {
	fr=fopen(cesta,"a+");
	if (x!=0)
	  fprintf(fr,"\n");
	fprintf(fr,"%s",znacka);
	fclose(fr);
      }

      /*****-*-*******-*/
      strcpy(cesta,znacka);
      strcat(cesta,".txt");
      fr=fopen(cesta,"r");
      b=0;
      x=0;
      delka=(strlen(typs));
      for(n=0;n<=delka;n++)
	typs[n]=toupper(typs[n]);
      while ( (fgets(zn,20,fr)) != NULL)
      {
	x++;
	nullzaenter(zn);
	delka=(strlen(zn));
	for(n=0;n<=delka;n++)
	  zn[n]=toupper(zn[n]);
	if ((strcmp(znacka,zn))==0)
	  b=1;
      }
      fclose(fr);
      if (b==0)
      {
	 fr=fopen(cesta,"a+");
	 if (x!=0)
	   fprintf(fr,"\n");
	 fprintf(fr,"%s",typs);
	 fclose(fr);
      }
      printf("\n\
 Pokud chcete do menu pridat obrazek (Format BMP,16 barev,150x100 pixelu)\n\
 zkopirujte ho do adresare %s a pojmenujte %s.bmp.\n\
 Pokud chcete pridat technicke udaje vytvorte v tomtez aresari textovy soubor\n\
 %s.inf (Maximalni delka radky 55 znaku).",dir,typs,typs);
      getch();
    }
  free((void *)prevod);
  prevod=NULL;
  }
  ////////////////upravit motocykl////////////////////////////////////
  if (v==2)
  {
    c=0;
    cprintf("Nazvy motocyklu:\r\n");
    done = findfirst("*.dat",&ffblk,0);
    while (!done)
    {
      c++;
      delka=strlen(ffblk.ff_name);
      ffblk.ff_name[delka-4]='\0';
      printf("%d) %s  ",c, ffblk.ff_name);
      done = findnext(&ffblk);
    }
    cprintf("\r\nZadej cislo motocyklu, ktery chces upravit (Max.%d).\r\n\
Pri zadani nuly opustite nabidku.: ",c);
    x=0;
    b=0;
    do
    {
      b=x;
      scanf("%d",&x);
      if (x==0)
	break;
      if (b==x)
	x=getchar();
      if (c==0)
      {
	x=0;
	break;
      }
    }
    while ((x<1)||(x>c));

    if (x!=0)
    {
      clrscr();
      findfirst("*.dat",&ffblk,0);
      if (x!=1)
	for(n=2;n<=x;n++)
	  findnext(&ffblk);
      strcpy(cesta,ffblk.ff_name);

      fr=fopen(cesta,"r");
      cprintf("%s",cesta);
      fscanf(fr,"%s\n",&znacka);
      printf("\nZnacka motocyklu (nelze zmenit): %s",znacka);
      fgets(typ,21,fr);
      printf("\n1) Nazev motocyklu (napr. CBR 600 F,max 20 znaku)):\n%s",typ);
      gotoxy(1,4);
      fscanf(fr,"%f",&prim_p);
      printf("\n2) Primarni prevod: %f",prim_p);
      fscanf(fr,"%f\n",&sek_p);
      printf("\n3) Sekundarni prevod: %f",sek_p);
      fscanf(fr,"%d\n",&poc_p);
      printf("\n4) Pocet prevodu: %d",poc_p);
      prevod=(float *) malloc(poc_p * sizeof(float));
      for(n=0;n<=(poc_p-1);n++)
      {
	fscanf(fr,"%f\n",&prevod[n]);
	printf("\n%d) Prevod c.%d: %f",5+n,n+1,prevod[n]);
	if (n==13)
	  getch();
      }
      n+=4;
      fscanf(fr,"%d\n",&c_ot);
      printf("\n%d) Cervene otacky: %d",++n,c_ot);
      b=n;
      fscanf(fr,"%d\n",&max_ot);
      printf("\n%d) Maximalni otacky: %d",++n,max_ot);
      fscanf(fr,"%d\n",&vizual);
      printf("\n%d) Typ motocyklu (1=Chopper,2=Silnice,3=Cross): %d",++n,vizual);
      fscanf(fr,"%d\n",&sirka);
      printf("\n%d) Sirka pneumatiky v mm: %d",++n,sirka);
      fscanf(fr,"%d\n",&vyska);
      printf("\n%d) Vyska pneumatiky v %%: %d",++n,vyska);
      fscanf(fr,"%d\n",&vel_kola);
      printf("\n%d) Velikost zad. kola v palcich: %d",++n,vel_kola);
      fclose(fr);
    /////////////////////////////////////////////////////////////////////////

      printf("\nZadejte cislo udaje ktery chcete zmenit: ");
      scanf("%d",&c);
      if ((c>=1)&&(c<=n))
      {
	if (c==1)
	{
	  printf("Zadej typ motocyklu (napr. CBR 600 F,max 20 znaku)):\n");
	  while ((x = getchar()) != '\n');
	   gets(typ);
	}

	if (c==2)
	{
	  printf("Zadej primarni prevod (pokud znas celkove prevody zadej 1.00):\n");
	  scanf("%f",&prim_p);
	}
	if (c==3)
	{
	  printf("Zadej sekundarni prevod (pokud znas celkove prevody zadej 1.00):\n");
	  scanf("%f",&sek_p);
	}
	if ((c>=b-6)&&(c<=b-1))
	{
	  printf("Zadej prevod cislo %d.: ",c-5+1);
	  scanf("%f",&prevod[c-5]);
	}
	if (c==4)
	{
	  printf("Zadej pocet prevodu:\n");
	  scanf("%d",&poc_p);
	  free((void *)prevod);
	  prevod=NULL;
	  prevod=(float *) malloc(poc_p * sizeof(float));
	  for (n=0;n<=(poc_p-1);n++)
	  {
	    printf("Zadej prevod cislo %d.: ",n+1);
	    scanf("%f",&prevod[n]);
	  }
	}
	if (c==b)
	{
	  printf("Zadej cervene otacky (kdyz nevite napiste maximalni):\n");
	  scanf("%d",&c_ot);
	}
	if (c==b+1)
	{
	  printf("Zadej maximalni otacky:\n");
	  scanf("%d",&max_ot);
	}
	if (c==b+2)
	{
	  printf("Zadej typ motocyklu (1=Choper,2=Silnice,3=Cross):\n");
	  scanf("%d",&vizual);
	}
	if (c==b+3)
	{
	  printf("Zadej sirku zadni pneumatiky v mm:\n");
	  scanf("%d",&sirka);
	}
	if (c==b+4)
	{
	  printf("Zadej vysku zadni pneu v procentech:\n");
	  scanf("%d",&vyska);
	}
	if (c==b+5)
	{
	  printf("Zadej velikost zadniho rafku v palcich:\n");
	  scanf("%d",&vel_kola);
	}
	n=0;
	do
	{
	  if (z=='\n')
	    n=1;
	  else
	    n=0;
	  if (n==0)
	    printf("Opravdu chcete upravit tento motocykl [A/N].");
	  z=getchar();
	  if ((z=='A')||(z=='a')||(z=='n')||(z=='N'))
	    break;
	  else
	    n=1;
	}
	while (1);

	if ((z=='A')||(z=='a'))
	{
	  fr = fopen(cesta, "w");
	  fprintf(fr,"%s\n",znacka);
	  fprintf(fr,"%s",typ);
	  fprintf(fr,"%f\n",prim_p);
	  fprintf(fr,"%f\n",sek_p);
	  fprintf(fr,"%d\n",poc_p);
	  for(n=0;n<=(poc_p-1);n++)
	    fprintf(fr,"%f\n",prevod[n]);
	  fprintf(fr,"%d\n",c_ot);
	  fprintf(fr,"%d\n",max_ot);
	  fprintf(fr,"%d\n",vizual);
	  fprintf(fr,"%d\n",sirka);
	  fprintf(fr,"%d\n",vyska);
	  fprintf(fr,"%d\n",vel_kola);
	  fclose(fr);
	  printf("\nOK");
	}
       free((void *)prevod);
       prevod=NULL;
      }

    }

  }
  /************smazat*motocykl***********************/
  if (v==3)
  {
    printf("Nazvy motocyklu:\n");
    done = findfirst("*.dat",&ffblk,0);
    c=0;
    x=0;
    while (!done)
    {
      c++;
      delka=strlen(ffblk.ff_name);
      ffblk.ff_name[delka-4]='\0';
      printf("%d) %s  ",c, ffblk.ff_name);
      done = findnext(&ffblk);
    }
    printf("\nZadej cislo motocyklu, ktery chces smazat (Max.%d):\n",c);
    x=0;
    b=0;
    do
    {
      b=x;
      scanf("%d",&x);
      if (x==0)
	break;
      if (b==x)
	x=getchar();
      if (c==0)
      {
	x=0;
	break;
      }
    }
    while ((x<1)||(x>c));

    if (x!=0)
    {
      n=0;
      do
      {
	if (z=='\n')
	  n=1;
	else
	  n=0;
	if (n==0)
	  printf("Opravdu chcete smazat tento motocykl [A/N].");
	z=getchar();
	if ((z=='A')||(z=='a')||(z=='n')||(z=='N'))
	  break;
	else
	  n=1;
      }
      while (1);
      if ((z=='N')||(z=='n'))
	x=0;// tzn. bez smazani
      if ((x>0)&&(x<=c))
      {
	findfirst("*.dat",&ffblk,0);
	if (x!=1)
	  for(n=2;n<=x;n++)
	    findnext(&ffblk);
	strcpy(cesta,ffblk.ff_name);
	//printf("%s",cesta);
	fr=fopen(cesta,"r");
	fscanf(fr,"%s\n",name);
	fclose(fr);
	strcpy(moto,name);
	err = delete_file(ffblk.ff_name);//dat
	if (!err)
	  printf("\nSmazan soubor %s\n",ffblk.ff_name);
	else
	  printf("\nSoubor %s nebyl smazan\n",ffblk.ff_name);
	delka=strlen(ffblk.ff_name);
	ffblk.ff_name[delka-3]= 'b';
	ffblk.ff_name[delka-2]= 'm';
	ffblk.ff_name[delka-1]= 'p';
	err = delete_file(ffblk.ff_name);  //bmp
	if (!err)
	  printf("\nSmazan soubor %s\n",ffblk.ff_name);
	else
	  printf("\nSoubor %s nebyl smazan\n",ffblk.ff_name);
	ffblk.ff_name[delka-3]= 'i';
	ffblk.ff_name[delka-2]= 'n';
	ffblk.ff_name[delka-1]= 'f';
	err = delete_file(ffblk.ff_name);    //inf
	if (!err)
	  printf("\nSmazan soubor %s\n",ffblk.ff_name);
	else
	  printf("\nSoubor %s nebyl smazan\n",ffblk.ff_name);
	strcpy(cesta,name);
	strcat(cesta,".txt");
	p=0;
	fr=fopen(cesta,"r");
	fw=fopen("pamet.swp","w");
	strcpy(name,ffblk.ff_name);
	delka=(strlen(name));
	name[delka-4] = '\0';
	delka=(strlen(name));
	for(n=0;n<=delka;n++)
	  name[n]=toupper(name[n]);
	while ( (fgets(znacka,20,fr)) != NULL)
	{
	  strcpy(pom,znacka);
	  nullzaenter(znacka);
	  delka=(strlen(znacka));
	  for(n=0;n<=delka;n++)
	    znacka[n]=toupper(znacka[n]);
	  if ((strcmp(name,znacka))!=0)
	    fprintf(fw,"%s",pom);
	  p++;
	}
	fclose(fw);
	fclose(fr);
	fr=fopen("pamet.swp","r");
	fw=fopen(cesta,"w");
	b=0;
	while ( (fgets(znacka,20,fr)) != NULL)
	{
	  b++;
	  if (b==(p-1))
	    nullzaenter(znacka);
	  fprintf(fw,"%s",znacka);
	}
	fclose(fr);
	fclose(fw);
	delete_file("pamet.swp");
	if (b==0)// soubor neobsahuje zadne motocykly-----------------------*/
	{
	  err = delete_file(cesta);
	  if (!err)
	    printf("\nSmazan soubor %s\n",cesta);
	  else
	    printf("\nSoubor %s nebyl smazan\n",cesta);
	  fr=fopen("znacky.ini","r");
	  fw=fopen("pamet.swp","w");
	  p=0;
	  while ( (fgets(znacka,20,fr)) != NULL)
	  {
	    strcpy(pom,znacka);
	    nullzaenter(znacka);
	    if ((strcmp(moto,znacka))!=0)
	      fprintf(fw,"%s",pom);
	    p++;
	  }
	  fclose(fw);
	  fclose(fr);
	  fr=fopen("pamet.swp","r");
	  fw=fopen("znacky.ini","w");
	  b=0;
	  while ( (fgets(znacka,20,fr)) != NULL)
	  {
	    b++;
	    if (b==(p-1))
	      nullzaenter(znacka);
	    fprintf(fw,"%s",znacka);
	  }
	  fclose(fr);
	  fclose(fw);
	  delete_file("pamet.swp");
	}
      getch();
      }
    }
    else
      printf("\nChyba: vymenit uzivatele.");
  v=0;
  }

  //if (v==4);
}
while(v!=4);
//opengraph(VGA,VGAHI,""/*curdir*/);
setgraphmode(getgraphmode());
}
/*-------------------------------------------------------------------------------
/*----------------------menu------------------------------------------------*/
/*---------------------------------------------------------------------------*/
int menu(char *typ)
{
 int mx,my;
 struct dostime_t t;
 int x,y,c,i,p,konec=0,k=1,bk=0,n/*,delka*/,l=0;
 int *pocm;
 FILE *fr,*fm;
 char znacka[20],vyber[25],cesta[50];
 clock_t start=0, end;
 int bmx,bmy,z;
 char cas[30],bcas[30];
 mx=0;
 my=0;
 if ((getgraphmode()) != VGAHI)
   setgraphmode(VGAHI);

 rangey(0,getmaxy());
 rangex(0,getmaxx());
 sensitive(16,16);
 locate(getmaxx()/2,getmaxy()/2);

 setfillstyle(7,4);
 bar(0,0,640,480);
 settextstyle(0,0,1);
 _dos_gettime(&t);
 sprintf(bcas,"%2d:%02d", t.hour, t.minute);
  outtextxy(10,8,bcas);
 setfillstyle(1,3);
 bar(615,5,635,25);
 line(615,5,635,25);
 line(615,25,635,5);

 settextstyle(0,0,1);
 bar(450,390,605,409);
 outtextxy(460,396,"Pridani motocyklu ");
 randomize();
 i=random(3);
 if (i==0)
 strcpy(cesta,"yam.bmp");
 if (i==1)
 strcpy(cesta,"hanzlik.bmp");
 if (i==2)
 strcpy(cesta,"stojka.bmp");

 zobraz_bmp(cesta,450,40);
 strcpy(cesta,"znacky.ini");
 if ((fr = fopen(cesta, "r"))== NULL)
 {
   printf("\nNelze otevrit soubor : %s",cesta);
   getch();
   return 1;
 }
 x=VX;
 y=VY;
 setfillstyle(9,3);
 p=0;
 settextstyle(3,0,1);
 while ( (fgets(znacka,20,fr)) != NULL)
 {
   nullzaenter(znacka);
   p++;
   bar(x-20,y+7,x-5,y+20);
   outtextxy(x,y,znacka);
   sound(y);
   delay(50);
   y+=25;
 }
 nosound();
 pocm=(int *) malloc(p * sizeof(int));
 for(n=0;n<=(p-1);n++)
   pocm[n]=0;

 en();

 do
 {
   bmx=mx;
   bmy=my;
   i=status(3,&mx,&my);

   strcpy(bcas,cas);
   _dos_gettime(&t);
   sprintf(cas,"%2d:%02d", t.hour, t.minute);
   if (strcmp(bcas,cas)!=0 )
   { sound(1000);
     setfillstyle(7,4);
     bar(0,0,50,20);
     settextstyle(0,0,1);
     outtextxy(10,8,cas);
     nosound();
   }
   /////////////////////////////////////////////////sporic///////////////
   if (( mx==bmx )&&(my==bmy))
   {
     end = clock();                    //pocet vterin do spusteni sporice
     delay(100);
     if  ( ((end-start)/(double)CLK_TCK) >  30)
     {
       fclose(fm);
       fclose(fr);
       return 3;//sporic
     }
   }
   else
     start = clock();
  /////////////////////////////////////////////////////////////////////////
   if (i==1)
   {
     //bar(450,390,605,409);
     if (( mx>=450 )&&(mx<=605))
       if ((my>=390)&&(my<409))
	 return 7;//options
     if (( mx>=614 )&&(mx<=634))
       if ((my>=5)&&(my<25))
	 konec = 1;
     if ( (mx>=(VX-20)) && (mx<=(VX-5)) )
     {
       k=((my-20)/25)+1;
       if ((k<=p)&&(my>=20))
       {
	 if (bk!=k)
	 {
	   setfillstyle(7,4);
	   bar(0,27,15,480);
	   setcolor(1);
	   setfillstyle(1,1);
	   fillellipse(9,k*25+8,5,5);
	   setcolor(15);

	   fseek(fr,0,SEEK_SET);//na zacatek souboru
	   for (n=1;n<=k;n++)
	   if ( (fgets(vyber,20,fr) ) == NULL)
	       return EOF;
	   nullzaenter(vyber);
	   strcpy(cesta,vyber);
	   strcat(cesta,".txt");
	   if ( (fm = fopen(cesta,"r"))== NULL)
	   {
	     printf("Nelze otevrit %s",cesta);
	     fclose(fm);
	     return EOF;
	   }//soubor obsahuje nazvy znacek
	   x=V2X,y=VY;
	   setfillstyle(7,4);
	   bar(x-25,0,x+195,getmaxx());
	   setfillstyle(9,3);
	   for (n=0;n<=(p-1);n++)
	     pocm[n]=0;
	   settextstyle(3,0,1);
	   while ( (fgets(znacka,20,fm)) != NULL)
	   {
	     pocm[k-1]++;
	     bar(x-20,y+7,x-5,y+20);
	     outtextxy(x,y,znacka);
	     sound(y);
	     delay(50);
	     y+=25;
	   }
	   nosound();
	   bk=k;
	   fclose(fm);
	 }
       }
     }

     if ( (mx>=(V2X-20)) && (mx<=(V2X-5)) )
     {
       l=((my-20)/25)+1;
       if ((my>=20)&&(pocm[k-1]!=0)&&(l<=pocm[k-1])){
	 if ( (fm = fopen(cesta,"r"))== NULL)
	 {
	   printf("Nelze otevrit %s",cesta);
	   fclose(fr);
	   return EOF;
	 }//soubor obsahuje nazvy znacek
	 for (n=1;n<=l;n++)
	   if ( (fgets(vyber,20,fm) ) == NULL)
	   return EOF;
	 fclose(fm);
	 nullzaenter(vyber);
	 strcpy(cesta,vyber);
	 strcat(cesta,".dat");
	 if ( (fm = fopen(cesta,"r"))== NULL)
	 { fclose(fr);
	   printf("Nelze otevrit : %s",cesta);
	   return EOF;
	 }//soubor obsahuje nazvy motorek
	 sound(100);
	 delay(100);
	 nosound();
	 fclose(fm);
	 fclose(fr);
	 strcpy(typ,cesta);
	 free(pocm);
	 return 0;
       }
     }
   }
 //if(i==2) ;
 //if(i==3) ;
 if (kbhit()!=0)
  {
   z=getch();
   if (z==27)
   {
     fclose(fm);
     fclose(fr);
     free(pocm);
     return 1;
   }
  }
 }
 while (konec != 1);
 fclose(fr);
 free(pocm);
 return 1;
 }
/*--------------------------podmenu----------------------------------------------*/
int podmenu(char *typ)
{
 if ((getgraphmode()) != VGAHI)
   setgraphmode(VGAHI);

 struct dostime_t t;
 FILE *fr,*bmp;
 int sirka_pneu,proc_vyska,x,y,delka,poc_p,konec=0,mx,my,i,n,c_ot,max_ot,typ_m,vel_kola,dalsi;
 int trat,bi;
 float prim_p,sek_p;
 float *prevod;
 float *konst;
 char znacka[20],model[20],obr[50],info[15],text[58],cas[20],bcas[20];

 setfillstyle(7,4);
 bar(0,0,640,480);
 _dos_gettime(&t);
 sprintf(cas,"%2d:%02d", t.hour, t.minute);
 setfillstyle(7,4);
 settextstyle(0,0,1);
 outtextxy(10,8,cas);
 setfillstyle(9,1);
 bar(540,440,608,460);
 settextstyle(1,0,2);
 outtextxy(545,438,"START");
 setfillstyle(0,4);
 bar(460,10,630,140);
 bar(460,140,460+40,140+12);
 bar(630,140,630-40,140+12);
 line(460,10,630,10);
 line(460+40,140,630-40,140);
 line(460,10,460,140+12);
 line(630,10,630,140+12);
 line(460,140+12,460+40,140+12);
 line(630,140+12,630-40,140+12);
 line(460+40,140,460+40,140+12);
 line(630-40,140,630-40,140+12);
 bar(460,10+PT,630,140+PT);
 bar(460,140+PT,460+40,140+PT+12);
 bar(630,140+PT,630-40,140+PT+12);
 line(460,10+PT,630,10+PT);
 line(460+40,140+PT,630-40,140+PT);
 line(460,10+PT,460,140+PT+12);
 line(630,10+PT,630,140+PT+12);
 line(460,140+12+PT,460+40,140+12+PT);
 line(630,140+12+PT,630-40,140+12+PT);
 line(460+40,140+PT,460+40,140+12+PT);
 line(630-40,140+PT,630-40,140+12+PT);
 setfillstyle(1,1);
 bar(460+4,140,460+40-4,140+12-4);
 bar(460+4,140+PT,460+40-4,140+12-4+PT);
 bar(630-40+4,140,630-4,140+12-4);
 bar(630-40+4,140+PT,630-4,140+12-4+PT);

 if ((fr = fopen(typ, "r"))== NULL)
 {
   printf("\nNelze otevrit %s",typ);
   return EOF;
 }
 fgets(znacka,20,fr);
 nullzaenter(znacka);
 settextstyle(3,0,5);
 outtextxy(15,5,znacka);
 fgets(model,20,fr);
 nullzaenter(model);
 settextstyle(0,0,1);
 outtextxy(472,127,model);


 /*********************************************/
 fscanf(fr,"%f",&sek_p);
 fscanf(fr,"%f",&prim_p);
 fscanf(fr,"%d",&poc_p);
 prevod=(float *) malloc(poc_p * sizeof(float));
 for (n=0;n<=(poc_p-1);n++)
   fscanf(fr,"%f",&prevod[n]);
 fscanf(fr,"%d",&c_ot);
 fscanf(fr,"%d",&max_ot);
 fscanf(fr,"%d",&typ_m);
 fscanf(fr,"%d",&sirka_pneu);
 fscanf(fr,"%d",&proc_vyska);
 fscanf(fr,"%d",&vel_kola);

 konst=(float *) malloc((poc_p+1) * sizeof(float));
 konst[0] = 0;
 for (n=1;n<=poc_p;n++)
  {
   sprintf(text,"%1d. %3.0f Km\h",n,c_ot*(M_PI*((vel_kola*2.54/100.0)+(2.0*(sirka_pneu/1000.0)*(proc_vyska/100.0)))) * 0.06 * (1/(prim_p*sek_p*prevod[n-1])));
   outtextxy(507,295+n*8,text);
  }
 free((void *)prevod);
 prevod=NULL;
/*****************************************************/
 fclose(fr);






 strcpy(obr,typ);
 delka=(strlen(obr));
 obr[delka-3]='i';
 obr[delka-2]='n';
 obr[delka-1]='f';
 if ((fr = fopen(obr, "r"))!= NULL)
 {
   x=15;y=45;
   settextstyle(0,0,1);
   while ( (fgets(text,56,fr)) != NULL)
   {
     nullzaenter(text);
     y+=12;
     outtextxy(x,y,text);
   }
   fclose(fr);
 }
 strcpy(obr,typ);
 delka=(strlen(obr));
 obr[delka-3]='b';
 obr[delka-2]='m';
 obr[delka-1]='p';
 if ((bmp = fopen(obr, "r"))!= NULL)
   zobraz_bmp(obr,470,20);
 else
   zobraz_bmp("default.bmp",470,20);
 fclose(bmp);

 if ((bmp = fopen("0.bmp", "r"))!= NULL)
    zobraz_bmp("0.bmp",470,20+PT);
 else
   zobraz_bmp("default.bmp",470,20+PT);
 fclose(bmp);
 en();
 do
 {
   strcpy(bcas,cas);
   _dos_gettime(&t);
   sprintf(cas,"%2d:%02d", t.hour, t.minute);
   if (strcmp(bcas,cas)!=0 )
   { sound(1000);
     setfillstyle(7,4);
     bar(0,0,50,20);
     settextstyle(0,0,1);
     outtextxy(10,8,cas);
     nosound();
   }
   bi=i;
   i=status(3,&mx,&my);
   if ((i==1)&&(bi!=1))
   {
     if ((mx>=540)&&(mx<=608)&&(my>=440)&&(my<460))
	return 1;

     if ((mx>=460+4)&&(mx<=460+40-4)&&(my>=140)&&(my<140+12-4))
	zmena_moto(znacka,1,typ);
     if ((mx>=630-40+4)&&(mx<=630-4)&&(my>=140)&&(my<140+12-4))
	zmena_moto(znacka,2,typ);
     /*if ((mx>=460+4)&&(mx<=460+40-4)&&(my>=140+PT)&&(my<140+12-4+PT))
	 predchozi_trat
     if ((mx>=630-40+4)&&(mx<=630-4)&&(my>=140+PT)&&(my<140+12-4+PT))
	dalsi_ trat*/

   }
   if(i==2)  konec=1;
 }
 while(!konec);
 return 0;
}
/////////////////////////////////////////////////////////////////////
void zmena_moto(char *znacka,int zmena,char *typ)//1=dolu 2=nahoru
{
  FILE *f;
  char cesta[16],x[11],nazev[21],text[57],model[16];
  int max=0,c=0,i,delka,py,px;
  int sirka_pneu,proc_vyska,poc_p,c_ot,max_ot,typ_m,vel_kola;
 float prim_p,sek_p;
 float *prevod;
 float *konst;
 char m[20];


  sound(100);
  strcpy(model,typ);
  delka=strlen(typ);
  model[delka-4] = '\0';
  strcpy(cesta,znacka);
  strcat(cesta,".txt");
  f=fopen(cesta,"r");
  while ( (fgets(x,10,f)) != NULL)
  {
  max++;
  nullzaenter(x);
  if (strcmp(x,model)==0)
    c=max;
  }
  fclose(f);
  nosound();
  if (max==1)
    return;
  if (zmena==1)
    c--;
  if (zmena==2)
    c++;
  if (c>max)
    c=1;
  if (c<1)
    c=max;
  f=fopen(cesta,"r");
  for (i=1;i<=c;i++)
    fgets(model,10,f);
  fclose(f);
  nosound();
  nullzaenter(model);
  strcpy(cesta,model);
  strcat(cesta,".dat");
  f=fopen(cesta,"r");
  fgets(nazev,20,f);
 /***-*/
 fgets(m,20,f);
// nullzaenter(model);
// settextstyle(0,0,1);
// outtextxy(472,127,model);
 /*********************************************/
 fscanf(f,"%f",&sek_p);
 fscanf(f,"%f",&prim_p);
 fscanf(f,"%d",&poc_p);
 prevod=(float *) malloc(poc_p * sizeof(float));
 for (i=0;i<=(poc_p-1);i++)
   fscanf(f,"%f",&prevod[i]);
 fscanf(f,"%d",&c_ot);
 fscanf(f,"%d",&max_ot);
 fscanf(f,"%d",&typ_m);
 fscanf(f,"%d",&sirka_pneu);
 fscanf(f,"%d",&proc_vyska);
 fscanf(f,"%d",&vel_kola);

 konst=(float *) malloc((poc_p+1) * sizeof(float));
 konst[0] = 0;
 //smazat cast obrazovky
 setfillstyle(7,4);
 bar(507,295+8,507,295+7*8);

 for (i=1;i<=poc_p;i++)
  {
   sprintf(text,"%1d. %3.0f Km\h",i,c_ot*(M_PI*((vel_kola*2.54/100.0)+(2.0*(sirka_pneu/1000.0)*(proc_vyska/100.0)))) * 0.06 * (1/(prim_p*sek_p*prevod[i-1])));
   outtextxy(507,295+i*8,text);
  }
 free((void *)prevod);
 prevod=NULL;

  fclose(f);
  nullzaenter(nazev);
  setfillstyle(7,4);
  bar(0,52,457,480);
  strcpy(cesta,model);
  strcat(cesta,".inf");
  if ((f = fopen(cesta, "r"))!= NULL)
  {
    px=15;
    py=45;
    settextstyle(0,0,1);
    while ( (fgets(text,56,f)) != NULL)
    {
      nullzaenter(text);
      py+=12;
      outtextxy(px,py,text);
    }
    fclose(f);
  }
 setfillstyle(0,4);
 //bar(460+2,10+2,630-2,140-2);
 bar(460+2,120,630-2,140-2);
 outtextxy(472,127,nazev);

 strcpy(cesta,model);
 strcat(cesta,".bmp");
 if ((f = fopen(cesta, "r"))!= NULL)
   zobraz_bmp(cesta,470,20);
 else
   zobraz_bmp("default.bmp",470,20);
 fclose(f);

 strcpy(typ,model);
 delka=strlen(typ);
 typ[delka] = '.';
 typ[delka+1] = 'd';
 typ[delka+2] = 'a';
 typ[delka+3] = 't';
 typ[delka+4] = '\0';
 delay(500);
}

void nullzaenter(char *retezec)
{
int delka;
delka=strlen(retezec);
if ( retezec[delka-1] == '\n')
  retezec[delka-1] = '\0';
}

void sporic(int poc_bodu,int z,int posun)
/*pocet usecek,spozdeni v ms,posun v pixelech*/
{
struct dostime_t t;
register int p,f;
int   *x,*y,*px,*py,*i,*barva;
int   maxx,maxy,maxcolor,stranka=0,c=0;
float *uhel;
char  cas[30];

if ((getgraphmode()) != VGAMED)
  setgraphmode(VGAMED);

settextstyle(3,0,1);
poc_bodu*=2;
x=(int *) malloc(poc_bodu * sizeof(int));
y=(int *) malloc(poc_bodu * sizeof(int));
px=(int *) malloc(poc_bodu * sizeof(int));
py=(int *) malloc(poc_bodu * sizeof(int));
i=(int *) malloc(poc_bodu * sizeof(int));
barva=(int *) malloc((poc_bodu/2) * sizeof(int));
uhel=(float *) malloc(poc_bodu * sizeof(float));
randomize();
maxcolor=getmaxcolor();maxx=getmaxx();maxy=getmaxy();
for(p=0;p<=poc_bodu-1;p++)
{
  i[p]=0;
  x[p]=random(maxx);
  y[p]=random(maxy);
  uhel[p]=random(6283)/1000.0;
  px[p]=x[p];
  py[p]=y[p];
}
for(p=0;p<=poc_bodu/2-1;p++)
  do
    barva[p]=random(maxcolor);
  while
    (barva[p]==0);
p=-1;
do
{
  if (p==poc_bodu-1)
  {
    if(stranka==0)
      stranka=1;
    else stranka=0;
      setactivepage(stranka);
    cleardevice();
    for(f=0;f<=poc_bodu-1;f+=2)
    {
      setcolor(barva[f/2]);
      line(px[f],py[f],px[f+1],py[f+1]);
    }
    setvisualpage(stranka);
    _dos_gettime(&t);
    sprintf(cas,"%2d:%02d", t.hour, t.minute);
    outtextxy(0,0,cas);
    delay(z);
    p=0;
  }
  else
    p++;
  i[p]+=posun;
  if ((px[p]>=0)&&(px[p]<=maxx)&&(py[p]>=0)&&(py[p]<=maxy))
  {
    px[p]=x[p]+cos(uhel[p])*i[p];
    py[p]=y[p]-sin(uhel[p])*i[p];
  }
  else
  {
    if ((px[p]<=0)||(px[p]>=maxx))
    {
      uhel[p] = M_PI - uhel[p];
      if (px[p]>=maxx)
	px[p]-=posun;
      else
	px[p]+=posun;
      x[p]=px[p];
      y[p]=py[p];
    }
    else
    {
      uhel[p] = -uhel[p];
      if (py[p]>=maxy)
	py[p]-=posun;
      else
	py[p]+=posun;
      x[p]=px[p];
      y[p]=py[p];
    }
    /*uhel[p]+=random(20)/100.0;/*odchylka 0,2rad*/
    i[p]=0;
  }
  if (kbhit()!=0)
  {
    c=getch();
    if ((c==27)||(c==32)||(c==13))
      break;
  }
}
while(1);

free((void *)x);
free((void *)y);
free((void *)px);
free((void *)py);
free((void *)i);
free((void *)barva);
free((void *)uhel);
x=NULL;
y=NULL;
px=NULL;
py=NULL;
i=NULL;
barva=NULL;
uhel=NULL;
}


///////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////start/////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////


int start (char *typ/*,char *trat*/)
{

 int   rychlost=0,otacky=0,stupen=0,znak=32,bznak,plus_ot,poloha,bs,mx,my,ms;
 float *konst;
 int   poc_p,c_ot,max_ot;

 en();
 FILE  *fmoto/*,*ftrat*/;
 int   n,stranka=0,i;
 int   typ_m,vel_kola,sirka_pneu,proc_vyska;
 char  znacka[20],model[20];
 float prim_p,sek_p,obvod;
 float *prevod;

 typedef struct {
 unsigned char  p1 : 4;
 unsigned char  p2 : 4;
 }PIXEL;

 if ((getgraphmode()) != VGAMED)
   setgraphmode(VGAMED);

 // zmena barev palety
 if ((fmoto = fopen("barvy.pal", "rb"))== NULL)
 {
   printf("\nNelze otevrit barvy.pal");
   getch();
   return EOF;
 }
 else
 {
 unsigned char palbmp[4*16];  /* paleta BMP*/
 fread(palbmp, 16*4, 1, fmoto);
 fclose(fmoto);
 Setvgapalette(palbmp);
 }

 if ((fmoto = fopen(typ, "r"))== NULL)
 {
   printf("\nNelze otevrit %s",typ);
   getch();
   return EOF;
 }

 fgets(znacka,20,fmoto);
 nullzaenter(znacka);
 fgets(model,20,fmoto);
 nullzaenter(model);
 fscanf(fmoto,"%f",&sek_p);
 fscanf(fmoto,"%f",&prim_p);
 fscanf(fmoto,"%d",&poc_p);
 prevod=(float *) malloc(poc_p * sizeof(float));
 for (n=0;n<=(poc_p-1);n++)
   fscanf(fmoto,"%f",&prevod[n]);
 fscanf(fmoto,"%d",&c_ot);
 fscanf(fmoto,"%d",&max_ot);
 fscanf(fmoto,"%d",&typ_m);/**************typ moto*******************************/
 fscanf(fmoto,"%d",&sirka_pneu);
 fscanf(fmoto,"%d",&proc_vyska);
 fscanf(fmoto,"%d",&vel_kola);
 fclose(fmoto);
 plus_ot=c_ot/70.0;
 /////////////////////////////////////////////////////////////////////////
 obvod= M_PI*((vel_kola*2.54/100.0)+(2.0*(sirka_pneu/1000.0)*(proc_vyska/100.0)));
 konst=(float *) malloc((poc_p+1) * sizeof(float));
 konst[0] = 0;
 for (n=1;n<=poc_p;n++)
   konst[n] = obvod * 0.06 * (1/(prim_p*sek_p*prevod[n-1]));
 free((void *)prevod);
 prevod=NULL;
 ////////////////////////////////////////////////////////////////////////
 /*if ((ftrat = fopen(typ, "r"))== NULL)
 {
   printf("\nNelze otevrit %s",typ);
   getch();
   return EOF;
 }
 fclose(ftrat);   */



 /******rozhodnuti o typu motocyklu************************/
 /*****(1=Choper,2=Silnice,3=Cross)************************/
 /*********************************************************/


 ////////////////////////////////////////////////////////////////////////

 if (typ_m==1)                  /*   chopper ***********/
 {
 int j;
 FILE *f;

 PIXEL pole[98/2*121];

 int body[8];
 body[0]=320-60;
 body[1]=176;
 body[2]=320+60;
 body[3]=176;
 body[4]=320+220;
 body[5]=350;
 body[6]=320-220;
 body[7]=350;

 char *fname[7] = {
 "h3levo.tex","h2levo.tex","h1levo.tex","hrovne.tex",
 "h1pravo.tex","h2pravo.tex","h3pravo.tex"
  };
 char *wheel[3] = {
 "hwheel.tex","hwheer.tex","hwheep.tex"
  };


  // textura panelu-------------------
  PIXEL  paneltex[118/2*57];
  f=fopen("panel.tex","rb");
  fread(paneltex,118/2*57,1,f);
  fclose(f);
  //-----------------------------------
  rychlost=0;
  otacky=0;
  stupen=0;
  znak=32;
  int bpoloha=poloha=3;

 int bms,bpulsec,pulsec,time,stop=0,speed=0;
 float km=0.0;
 struct dostime_t t;
 clock_t start,end,a=clock();
 char skm[10]="0.0 Km",cas[15]="0m 0s",prum[45]=" ";
 int pm=0;
 char s[15];
 int x=0;
 char w=0,bw=0,z1=0,z2=0,cs=1;
 //setaspectratio(2,3);
 int frame=0;
 end=start=clock();
 float jf=0;
//------------------------------------------------------------------------------
 do
 {
 //rychlost=otacky*konst[stupen];
 if (stranka==0)
   stranka=1;
 else
   stranka=0;
 setactivepage(stranka);
 //-------------zvuk------------------------------------
 for (i=0;i<=9;i++)
 {
 sound(otacky/50+i*3);
 delay(1);
 }
 sound((otacky+50)/50); //*/
 //-----------pozadi------------------------------------------
 //cleardevice();//mozno smazat
 setfillstyle(1,2);
 bar(0,350/2,640,350);
 setfillstyle(1,12);
 bar(0,0,640,350/2);
 setfillstyle(1,11);//zluta
 fillellipse(510-poloha,60,50,40);
 setfillstyle(1,7);
 fillpoly(4,body);

  //-----------mys------------------------------------------------------------




if (cs==1)
{
 ms=status(3,&mx,&my);
 if (rychlost<=0)
	locate(getmaxx()/2,getmaxy()/2);

 if ((ms==1)&&(stupen==0))//pridavani plynu na volnobeh
   otacky+=2*plus_ot;

 if (ms==1)//  zvysovani otacek
 {
      if (otacky<=c_ot/4)
	 otacky+=plus_ot*2.1/(stupen+1);
      if ((otacky<=c_ot/2)&&(otacky>c_ot/4))
	 otacky+=plus_ot*1.8/(stupen+1);
      if ((otacky>=c_ot/2)&&(otacky<((c_ot/4)*3)))
	otacky+=plus_ot*2.1/(stupen+1);
      if ((otacky>=(c_ot/4)*3)&&(otacky<((c_ot/8)*7)))
	otacky+=plus_ot*1.4/(stupen+1);
      if (otacky>=((c_ot/8)*7))
	otacky+=plus_ot*0.6/(stupen+1);
 }
 else
   otacky-=6;

 //---wheelie------------------------------------------------------
  bw=w;
  //bpoloha=poloha;
  if ((stupen == 0)&&(ms == 3)&&(otacky>c_ot*0.68))
  {
    w=1;
    bpoloha=1;
  }
  if (w==1)
  if ((stupen!=0)&&(otacky>c_ot*0.9)||(ms==2)||(ms==0)||(otacky<c_ot*0.5)&&(stupen!=1))
   w=0;
  poloha=mx/92.0;
  if (w==1)
    if (poloha > 4)
      poloha=4;
    else
      if (poloha < 2)
	poloha=2;

  //-------------------------------------------------------------------

  if ((ms==2)&&(stupen!=0))//  snizovani ryclosti
  {
    rychlost-=3;
    otacky=rychlost/konst[stupen];
    //otacky-=plus_ot;
  }
  if ((stupen==1)&&(ms==2))//jizda na neutral
    speed=otacky*konst[1];//pocatecni rychlost z neutralu
  if ((ms==3)&&(bms==1))
    stupen++;
  if ((ms==3)&&(bms==2))
    stupen--;
  if (stupen<=0)
  {
    stupen=0;
    if (otacky<=c_ot/11.1)
      otacky=c_ot/11.1;
    if ((otacky>c_ot/11.1)&&(ms!=1))
      otacky-=2*plus_ot;
  }
  if (stupen>=poc_p)
    stupen=poc_p;
  if ((bs != stupen)&&(bs != poc_p))
    if (konst[stupen]!=0)
      otacky=rychlost/konst[stupen];
    if (rychlost<=0)
      poloha=3;
    if (otacky<=0)
      otacky=0;
    if (otacky>=c_ot)
      otacky=c_ot;
    if (stupen!=0)
      rychlost=otacky*konst[stupen];
    else
    {
      if (ms==2)
	speed-=5;
      speed-=1;
      if (speed<=0)
	speed=0;
      rychlost=speed;
    }
    if ((bs == 0)&&(stupen == 1))
      rychlost=10;
    if (stupen==0)
      w=0;
    else
      if (rychlost==0)
	w=0;
    bs=stupen;
    bms=ms;
}

 //------------ukazatel mysi----------------------------------------------
 setcolor(5);
 setfillstyle(1,15);
 bar(320-35,335,320+35,345);
 setcolor(9);
 line(320-35+10*(mx/92.0),335,320-35+10*(mx/92.0),345);
 line(320-35+10*(mx/92.0)+1,335,320-35+10*(mx/92.0)+1,345);
 setcolor(WHITE);
 //---------------------------------------------------------------
 if (rychlost!=0)
 {
   //pm+=4*(/*zde je mozno napsat konstantu zatacky */mx/104.0-3.0);
   //jak bude tahnout do strany
   pm+=((/*konst*/mx-getmaxx()/2.0)/20.0)/1/(w+1);

   if ( ((pm<400)&&(pm>320-157)) || ((pm>-400)&&(pm<-320+160)) )
    {
      rychlost-=2;
      if (stupen!=0)
	 otacky=rychlost/konst[stupen];
      if (rychlost<=0)
	 rychlost=0;
       if (otacky<=0)
	 otacky=0;

      z1=random(5);
      z2=random(5);
      w=0;
    }
   else
     z2=z1=random(2);

 if (pm>getmaxx()/2.0)//konec obrazovky
 {
   pm=getmaxx()/2.0;
   poloha=3;
 }

 if (pm<-getmaxx()/2.0)
 {
   pm=-getmaxx()/2.0;
   poloha=3;
 }

 if (w==1) //-------------------wheelie---------------------------
 {
   if ((bw==0)||(poloha!=bpoloha))
   {
       f=fopen(wheel[poloha-2],"rb");
       fread(&pole,98/2*121,1,f);
       fclose(f);
   }
    x=0;
    for (i=0;i<=121-1;i++)
       for (j=0;j<=98-1;j+=2)
       {
	 if (pole[x].p1!=2)
	   putpixel(j+275+pm,i+190+z2,pole[x].p1);
	 if (pole[x].p2!=2)
	   putpixel(j+275+pm+1,i+190+z1,pole[x].p2);
	 x++;
       }
   }
   else
   {
     if ((poloha!=bpoloha)||(bw==1))
     {
       f=fopen(fname[poloha],"rb");
       fread(&pole,98/2*121,1,f);
       fclose(f);
     }
     x=0;
     for (i=0;i<=121-1;i++)
      for (j=0;j<=98-1;j+=2)
      {
	if (pole[x].p1!=2)
	  putpixel(j+275+pm,i+200+z2,pole[x].p1);
	if (pole[x].p2!=2)
	  putpixel(j+275+pm+1,i+200+z1,pole[x].p2);
	x++;
      }
      bpoloha=poloha;
      stop=0;
   }

 }
 else
 {
   if ((stop==0)||(bw==1))
   {
     f=fopen("hstop.tex","rb");
     fread(&pole,98/2*121,1,f);
     fclose(f);
   }
   x=0;
   for (i=0;i<=121-1;i++)
     for (j=0;j<=98-1;j+=2)
     {
       if (pole[x].p1!=2)
	 putpixel(j+272+pm,i+205,pole[x].p1);
       if (pole[x].p2!=2)
	 putpixel(j+272+pm+1,i+205,pole[x].p2);
       x++;
     }
  stop=1;
  poloha=3;
  bpoloha=1;
}

 //------------km-----------------------
      if (frame>=20)
   {
     jf=1/(20/((clock()-a)/(float) CLK_TCK));
     sprintf(prum,"%2.1f fps",1/jf);
     frame=0;
     a=clock();
   }
   else
    frame++;
   outtextxy(640-35,2,prum);

      /*if (( (clock() - start - end) / (float) CLK_TCK) >=jf)
      {  */            //fps
	km+=rychlost*jf/3600.0;
	sprintf(skm,"%.2f Km",km);
	time=((clock() - start) / (float) CLK_TCK);
	sprintf(cas,"%02dm %02ds",(time%3600)/60,(time%3600)%60);
	//cs=1;
	//end=clock()-start;

      /*}
      else
	cs=0;   */

      /*
      pulsec=((end - start) / (float) CLK_TCK)/0.1;
      if (pulsec!=bpulsec)
      {
	km+=rychlost*0.1/3600.0;
	sprintf(skm,"%.2f Km",km);
	time=((end - start) / (float) CLK_TCK);
	sprintf(cas,"%02dm %02ds",(time%3600)/60,(time%3600)%60);
	cs=1;
      }
      else
	cs=0;
      */
      settextstyle(2,0,4);
      outtextxy(20,20,skm);
//---------cas----------------------------------
      outtextxy(20,5,cas);
//----------prumerna rychlost-------------------------------------
  // sprintf(prum,"%3.f Km\\h",km/(time/3600.0));



//panel-------------------------------------------------------------
  x=0;
  for (i=0;i<=57-1;i++)
    for (j=0;j<=118-1;j+=2)
     {
      if (paneltex[x].p1!=9)
	putpixel(j+14,i+282,paneltex[x].p1);
      if (paneltex[x].p2!=9)
	putpixel(j+15,i+282,paneltex[x].p2);
      x++;

     }

  if (max_ot>c_ot)
  {
   setfillstyle(1,1);
   setcolor(1);
   pieslice(50,310,0,(int)(270-(c_ot/(float)max_ot)*270.0),35);
  }
  settextstyle(2,0,6);
  setcolor(BLACK);
  sprintf(s,"%3d",rychlost);
  outtextxy(86,309,s);
  settextstyle(2,0,1);
  outtextxy(116,319,"Km/h");
  sprintf(s,"%5d RPM",otacky);
  settextstyle(2,0,2);
  outtextxy(90,325,s);
  if (stupen==0)
  {
    setfillstyle(1,2);
    setcolor(2);
    pieslice(94,303,0,360,6);
    setcolor(15);
    settextstyle(2,0,3);
    outtextxy(93,299,"N");
  }
  else
  {
    setfillstyle(1,1);
    setcolor(1);
    pieslice(94,303,0,360,6);
    setcolor(15);
    settextstyle(2,0,3);
    sprintf(s,"%d",stupen);
    outtextxy(93,299,s);
  }
  setcolor(0);
  setfillstyle(1,0);
  pieslice(50,310,(int)(268-(otacky/(float)max_ot)*270.0),(int)(270-(otacky/(float)max_ot)*270.0),32);
//--------------------------------------------------------------------------
 if (kbhit())
   znak=getche();


 setvisualpage(stranka);



 }
 while
   (znak!=27);
 }

 if (typ_m==2)                  /*   silnice ***********/
 {
 int j;
 FILE *f;

 //char pole[90][146];
 PIXEL pole[90/2*146];

 int body[8];
 body[0]=320-60;
 body[1]=176;
 body[2]=320+60;
 body[3]=176;
 body[4]=320+220;
 body[5]=350;
 body[6]=320-220;
 body[7]=350;

 char *fname[7] = {
 "3levo.tex","2levo.tex","1levo.tex","rovne.tex",
 "1pravo.tex","2pravo.tex","3pravo.tex"
  };
 char *wheel[3] = {
 "wheel.tex","wheer.tex","wheep.tex"
  };


  // textura panelu-------------------
  PIXEL  paneltex[118/2*57];
  f=fopen("panel.tex","rb");
  fread(paneltex,118/2*57,1,f);
  fclose(f);
  //-----------------------------------
  rychlost=0;
  otacky=0;
  stupen=0;
  znak=32;
  int bpoloha=poloha=3;

 int bms,bpulsec,pulsec,time,stop=0,speed=0;
 float km=0.0;
 struct dostime_t t;
 clock_t start,end,a=clock();
 char skm[10]="0.0 Km",cas[15]="0m 0s",prum[45]=" ";
 int pm=0;
 char s[15];
 int x=0;
 char w=0,bw=0,z1=0,z2=0,cs=1;
 //setaspectratio(2,3);
 int frame=0;
 end=start=clock();
 float jf=0;
//------------------------------------------------------------------------------
 do
 {
 //rychlost=otacky*konst[stupen];
 if (stranka==0)
   stranka=1;
 else
   stranka=0;
 setactivepage(stranka);
 //-------------zvuk------------------------------------
 for (i=0;i<=9;i++)
 {
 sound(otacky/50+i*3);
 delay(1);
 }
 sound((otacky+50)/50); //*/
 //-----------pozadi------------------------------------------
 //cleardevice();//mozno smazat
 setfillstyle(1,2);
 bar(0,350/2,640,350);
 setfillstyle(1,12);
 bar(0,0,640,350/2);
 setfillstyle(1,11);//zluta
 fillellipse(510-poloha,60,50,40);
 setfillstyle(1,7);
 fillpoly(4,body);

  //-----------mys------------------------------------------------------------




if (cs==1)
{
 ms=status(3,&mx,&my);
 if (rychlost<=0)
	locate(getmaxx()/2,getmaxy()/2);

 if ((ms==1)&&(stupen==0))//pridavani plynu na volnobeh
   otacky+=2*plus_ot;

 if (ms==1)//  zvysovani otacek
 {
      if (otacky<=c_ot/4)
	 otacky+=plus_ot*2.1/(stupen+1);
      if ((otacky<=c_ot/2)&&(otacky>c_ot/4))
	 otacky+=plus_ot*1.8/(stupen+1);
      if ((otacky>=c_ot/2)&&(otacky<((c_ot/4)*3)))
	otacky+=plus_ot*2.1/(stupen+1);
      if ((otacky>=(c_ot/4)*3)&&(otacky<((c_ot/8)*7)))
	otacky+=plus_ot*1.4/(stupen+1);
      if (otacky>=((c_ot/8)*7))
	otacky+=plus_ot*0.6/(stupen+1);
 }
 else
   otacky-=6;

 //---wheelie------------------------------------------------------
  bw=w;
  //bpoloha=poloha;
  if ((stupen == 0)&&(ms == 3)&&(otacky>c_ot*0.68))
  {
    w=1;
    bpoloha=1;
  }
  if (w==1)
  if ((stupen!=0)&&(otacky>c_ot*0.9)||(ms==2)||(ms==0)||(otacky<c_ot*0.5)&&(stupen!=1))
   w=0;
  poloha=mx/92.0;
  if (w==1)
    if (poloha > 4)
      poloha=4;
    else
      if (poloha < 2)
	poloha=2;

  //-------------------------------------------------------------------

  if ((ms==2)&&(stupen!=0))//  snizovani ryclosti
  {
    rychlost-=3;
    otacky=rychlost/konst[stupen];
    //otacky-=plus_ot;
  }
  if ((stupen==1)&&(ms==2))//jizda na neutral
    speed=otacky*konst[1];//pocatecni rychlost z neutralu
  if ((ms==3)&&(bms==1))
    stupen++;
  if ((ms==3)&&(bms==2))
    stupen--;
  if (stupen<=0)
  {
    stupen=0;
    if (otacky<=c_ot/11.1)
      otacky=c_ot/11.1;
    if ((otacky>c_ot/11.1)&&(ms!=1))
      otacky-=2*plus_ot;
  }
  if (stupen>=poc_p)
    stupen=poc_p;
  if ((bs != stupen)&&(bs != poc_p))
    if (konst[stupen]!=0)
      otacky=rychlost/konst[stupen];
    if (rychlost<=0)
      poloha=3;
    if (otacky<=0)
      otacky=0;
    if (otacky>=c_ot)
      otacky=c_ot;
    if (stupen!=0)
      rychlost=otacky*konst[stupen];
    else
    {
      if (ms==2)
	speed-=5;
      speed-=1;
      if (speed<=0)
	speed=0;
      rychlost=speed;
    }
    if ((bs == 0)&&(stupen == 1))
      rychlost=10;
    if (stupen==0)
      w=0;
    else
      if (rychlost==0)
	w=0;
    bs=stupen;
    bms=ms;
}

 //------------ukazatel mysi----------------------------------------------
 setcolor(5);
 setfillstyle(1,15);
 bar(320-35,335,320+35,345);
 setcolor(9);
 line(320-35+10*(mx/92.0),335,320-35+10*(mx/92.0),345);
 line(320-35+10*(mx/92.0)+1,335,320-35+10*(mx/92.0)+1,345);
 setcolor(WHITE);
 //---------------------------------------------------------------
 if (rychlost!=0)
 {
   //pm+=4*(/*zde je mozno napsat konstantu zatacky */mx/104.0-3.0);
   //jak bude tahnout do stranz
   pm+=((/*konst*/mx-getmaxx()/2.0)/20.0)/1/(w+1);

   if ( ((pm<400)&&(pm>320-157)) || ((pm>-400)&&(pm<-320+160)) )
    {
      rychlost-=2;
      if (stupen!=0)
	 otacky=rychlost/konst[stupen];
      if (rychlost<=0)
	 rychlost=0;
       if (otacky<=0)
	 otacky=0;

      z1=random(5);
      z2=random(5);
      w=0;
    }
   else
     z2=z1=random(2);

 if (pm>getmaxx()/2.0)//konec obrazovky
 {
   pm=getmaxx()/2.0;
   poloha=3;
 }

 if (pm<-getmaxx()/2.0)
 {
   pm=-getmaxx()/2.0;
   poloha=3;
 }

 if (w==1) //-------------------wheelie---------------------------
 {
   if ((bw==0)||(poloha!=bpoloha))
   {
       f=fopen(wheel[poloha-2],"rb");
       fread(&pole,68/2*146,1,f);
       fclose(f);
   }
    x=0;
    for (i=0;i<=146-1;i++)
       for (j=0;j<=68-1;j+=2)
       {
	 if (pole[x].p1!=9)
	   putpixel(j+282+pm,i+165+z2,pole[x].p1);
	 if (pole[x].p2!=9)
	   putpixel(j+282+pm+1,i+165+z1,pole[x].p2);
	 x++;
       }
   }
   else
   {
     if ((poloha!=bpoloha)||(bw==1))
     {
       f=fopen(fname[poloha],"rb");
       fread(&pole,45*146,1,f);
       fclose(f);
     }
     x=0;
     for (i=0;i<=120-1;i++)
      for (j=0;j<=90-1;j+=2)
      {
	if (pole[x].p1!=9)
	  putpixel(j+275+pm,i+200+z2,pole[x].p1);
	if (pole[x].p2!=9)
	  putpixel(j+275+pm+1,i+200+z1,pole[x].p2);
	x++;
      }
      bpoloha=poloha;
      stop=0;
   }

 }
 else
 {
   if ((stop==0)||(bw==1))
   {
     f=fopen("stop.tex","rb");
     fread(&pole,56/2*145,1,f);
     fclose(f);
   }
   x=0;
   for (i=0;i<=145-1;i++)
     for (j=0;j<=56-1;j+=2)
     {
       if (pole[x].p1!=9)
	 putpixel(j+295+pm,i+180,pole[x].p1);
       if (pole[x].p2!=9)
	 putpixel(j+295+pm+1,i+180,pole[x].p2);
       x++;
     }
  stop=1;
  poloha=3;
  bpoloha=1;
}

 //------------km-----------------------
      if (frame>=20)
   {
     jf=1/(20/((clock()-a)/(float) CLK_TCK));
     sprintf(prum,"%2.1f fps",1/jf);
     frame=0;
     a=clock();
   }
   else
    frame++;
   outtextxy(640-35,2,prum);

      /*if (( (clock() - start - end) / (float) CLK_TCK) >=jf)
      {  */            //fps
	km+=rychlost*jf/3600.0;
	sprintf(skm,"%.2f Km",km);
	time=((clock() - start) / (float) CLK_TCK);
	sprintf(cas,"%02dm %02ds",(time%3600)/60,(time%3600)%60);
	//cs=1;
	//end=clock()-start;

      /*}
      else
	cs=0;   */

      /*
      pulsec=((end - start) / (float) CLK_TCK)/0.1;
      if (pulsec!=bpulsec)
      {
	km+=rychlost*0.1/3600.0;
	sprintf(skm,"%.2f Km",km);
	time=((end - start) / (float) CLK_TCK);
	sprintf(cas,"%02dm %02ds",(time%3600)/60,(time%3600)%60);
	cs=1;
      }
      else
	cs=0;
      */
      settextstyle(2,0,4);
      outtextxy(20,20,skm);
//---------cas----------------------------------
      outtextxy(20,5,cas);
//----------prumerna rychlost-------------------------------------
  // sprintf(prum,"%3.f Km\\h",km/(time/3600.0));



//panel-------------------------------------------------------------
  x=0;
  for (i=0;i<=57-1;i++)
    for (j=0;j<=118-1;j+=2)
     {
      if (paneltex[x].p1!=9)
	putpixel(j+14,i+282,paneltex[x].p1);
      if (paneltex[x].p2!=9)
	putpixel(j+15,i+282,paneltex[x].p2);
      x++;

     }

  if (max_ot>c_ot)
  {
   setfillstyle(1,1);
   setcolor(1);
   pieslice(50,310,0,(int)(270-(c_ot/(float)max_ot)*270.0),35);
  }
  settextstyle(2,0,6);
  setcolor(BLACK);
  sprintf(s,"%3d",rychlost);
  outtextxy(86,309,s);
  settextstyle(2,0,1);
  outtextxy(116,319,"Km/h");
  sprintf(s,"%5d RPM",otacky);
  settextstyle(2,0,2);
  outtextxy(90,325,s);
  if (stupen==0)
  {
    setfillstyle(1,2);
    setcolor(2);
    pieslice(94,303,0,360,6);
    setcolor(15);
    settextstyle(2,0,3);
    outtextxy(93,299,"N");
  }
  else
  {
    setfillstyle(1,1);
    setcolor(1);
    pieslice(94,303,0,360,6);
    setcolor(15);
    settextstyle(2,0,3);
    sprintf(s,"%d",stupen);
    outtextxy(93,299,s);
  }
  setcolor(0);
  setfillstyle(1,0);
  pieslice(50,310,(int)(268-(otacky/(float)max_ot)*270.0),(int)(270-(otacky/(float)max_ot)*270.0),32);
//--------------------------------------------------------------------------
 if (kbhit())
   znak=getche();


 setvisualpage(stranka);



 }
 while
   (znak!=27);
 }

 if (typ_m==3)                  /*   cross ***********/
 {
 int j;
 FILE *f;

 //char pole[90][146];
 PIXEL pole[90/2*157];

 int body[8];
 body[0]=320-60;
 body[1]=176;
 body[2]=320+60;
 body[3]=176;
 body[4]=320+220;
 body[5]=350;
 body[6]=320-220;
 body[7]=350;

 char *fname[7] = {
 "c3levo.tex","c2levo.tex","c1levo.tex","crovne.tex",
 "c1pravo.tex","c2pravo.tex","c3pravo.tex"
  };
 char *wheel[3] = {
 "cwheel.tex","cwheer.tex","cwheep.tex"
  };


  // textura panelu-------------------
  PIXEL  paneltex[118/2*57];
  f=fopen("panel.tex","rb");
  fread(paneltex,118/2*57,1,f);
  fclose(f);
  //-----------------------------------
  rychlost=0;
  otacky=0;
  stupen=0;
  znak=32;
  int bpoloha=poloha=3;

 int bms,bpulsec,pulsec,time,stop=0,speed=0;
 float km=0.0;
 struct dostime_t t;
 clock_t start,end,a=clock();
 char skm[10]="0.0 Km",cas[15]="0m 0s",prum[45]=" ";
 int pm=0;
 char s[15];
 int x=0;
 char w=0,bw=0,z1=0,z2=0,cs=1;
 //setaspectratio(2,3);
 int frame=0;
 end=start=clock();
 float jf=0;
//------------------------------------------------------------------------------
 do
 {
 //rychlost=otacky*konst[stupen];
 if (stranka==0)
   stranka=1;
 else
   stranka=0;
 setactivepage(stranka);
 //-------------zvuk------------------------------------
 for (i=0;i<=9;i++)
 {
 sound(otacky/50+i*3);
 delay(1);
 }
 sound((otacky+50)/50); //*/
 //-----------pozadi------------------------------------------
 //cleardevice();//mozno smazat
 setfillstyle(1,2);
 bar(0,350/2,640,350);
 setfillstyle(1,12);
 bar(0,0,640,350/2);
 setfillstyle(1,11);//zluta
 fillellipse(510-poloha,60,50,40);
 setfillstyle(1,7);
 fillpoly(4,body);

  //-----------mys------------------------------------------------------------




if (cs==1)
{
 ms=status(3,&mx,&my);
 if (rychlost<=0)
	locate(getmaxx()/2,getmaxy()/2);

 if ((ms==1)&&(stupen==0))//pridavani plynu na volnobeh
   otacky+=2*plus_ot;

 if (ms==1)//  zvysovani otacek
 {
      if (otacky<=c_ot/4)
	 otacky+=plus_ot*2.1/(stupen+1);
      if ((otacky<=c_ot/2)&&(otacky>c_ot/4))
	 otacky+=plus_ot*1.8/(stupen+1);
      if ((otacky>=c_ot/2)&&(otacky<((c_ot/4)*3)))
	otacky+=plus_ot*2.1/(stupen+1);
      if ((otacky>=(c_ot/4)*3)&&(otacky<((c_ot/8)*7)))
	otacky+=plus_ot*1.4/(stupen+1);
      if (otacky>=((c_ot/8)*7))
	otacky+=plus_ot*0.6/(stupen+1);
 }
 else
   otacky-=6;

 //---wheelie------------------------------------------------------
  bw=w;
  //bpoloha=poloha;
  if ((stupen == 0)&&(ms == 3)&&(otacky>c_ot*0.68))
  {
    w=1;
    bpoloha=1;
  }
  if (w==1)
  if ((stupen!=0)&&(otacky>c_ot*0.9)||(ms==2)||(ms==0)||(otacky<c_ot*0.5)&&(stupen!=1))
   w=0;
  poloha=mx/92.0;
  if (w==1)
    if (poloha > 4)
      poloha=4;
    else
      if (poloha < 2)
	poloha=2;

  //-------------------------------------------------------------------

  if ((ms==2)&&(stupen!=0))//  snizovani ryclosti
  {
    rychlost-=3;
    otacky=rychlost/konst[stupen];
    //otacky-=plus_ot;
  }
  if ((stupen==1)&&(ms==2))//jizda na neutral
    speed=otacky*konst[1];//pocatecni rychlost z neutralu
  if ((ms==3)&&(bms==1))
    stupen++;
  if ((ms==3)&&(bms==2))
    stupen--;
  if (stupen<=0)
  {
    stupen=0;
    if (otacky<=c_ot/11.1)
      otacky=c_ot/11.1;
    if ((otacky>c_ot/11.1)&&(ms!=1))
      otacky-=2*plus_ot;
  }
  if (stupen>=poc_p)
    stupen=poc_p;
  if ((bs != stupen)&&(bs != poc_p))
    if (konst[stupen]!=0)
      otacky=rychlost/konst[stupen];
    if (rychlost<=0)
      poloha=3;
    if (otacky<=0)
      otacky=0;
    if (otacky>=c_ot)
      otacky=c_ot;
    if (stupen!=0)
      rychlost=otacky*konst[stupen];
    else
    {
      if (ms==2)
	speed-=5;
      speed-=1;
      if (speed<=0)
	speed=0;
      rychlost=speed;
    }
    if ((bs == 0)&&(stupen == 1))
      rychlost=10;
    if (stupen==0)
      w=0;
    else
      if (rychlost==0)
	w=0;
    bs=stupen;
    bms=ms;
}

 //------------ukazatel mysi----------------------------------------------
 setcolor(5);
 setfillstyle(1,15);
 bar(320-35,335,320+35,345);
 setcolor(9);
 line(320-35+10*(mx/92.0),335,320-35+10*(mx/92.0),345);
 line(320-35+10*(mx/92.0)+1,335,320-35+10*(mx/92.0)+1,345);
 setcolor(WHITE);
 //---------------------------------------------------------------
 if (rychlost!=0)
 {
   //pm+=4*(/*zde je mozno napsat konstantu zatacky */mx/104.0-3.0);
   //jak bude tahnout do stranz
   pm+=((/*konst*/mx-getmaxx()/2.0)/20.0)/1/(w+1);

   if ( ((pm<400)&&(pm>320-157)) || ((pm>-400)&&(pm<-320+160)) )
    {
      rychlost-=2;
      if (stupen!=0)
	 otacky=rychlost/konst[stupen];
      if (rychlost<=0)
	 rychlost=0;
       if (otacky<=0)
	 otacky=0;

      z1=random(5);
      z2=random(5);
      w=0;
    }
   else
     z2=z1=random(2);

 if (pm>getmaxx()/2.0)//konec obrazovky
 {
   pm=getmaxx()/2.0;
   poloha=3;
 }

 if (pm<-getmaxx()/2.0)
 {
   pm=-getmaxx()/2.0;
   poloha=3;
 }

 if (w==1) //-------------------wheelie---------------------------
 {
   if ((bw==0)||(poloha!=bpoloha))
   {
       f=fopen(wheel[poloha-2],"rb");
       fread(&pole,68/2*157,1,f);
       fclose(f);
   }
    x=0;
    for (i=0;i<=157-1;i++)
       for (j=0;j<=68-1;j+=2)
       {
	 if (pole[x].p1!=2)
	   putpixel(j+282+pm,i+165+z2,pole[x].p1);
	 if (pole[x].p2!=2)
	   putpixel(j+282+pm+1,i+165+z1,pole[x].p2);
	 x++;
       }
   }
   else
   {
     if ((poloha!=bpoloha)||(bw==1))
     {
       f=fopen(fname[poloha],"rb");
       fread(&pole,45*127,1,f);
       fclose(f);
     }
     x=0;
     for (i=0;i<=127-1;i++)
      for (j=0;j<=90-1;j+=2)
      {
	if (pole[x].p1!=2)
	  putpixel(j+275+pm,i+200+z2,pole[x].p1);
	if (pole[x].p2!=2)
	  putpixel(j+275+pm+1,i+200+z1,pole[x].p2);
	x++;
      }
      bpoloha=poloha;
      stop=0;
   }

 }
 else
 {
   if ((stop==0)||(bw==1))
   {
     f=fopen("cstop.tex","rb");
     fread(&pole,72/2*136,1,f);
     fclose(f);
   }
   x=0;
   for (i=0;i<=136-1;i++)
     for (j=0;j<=72-1;j+=2)
     {
       if (pole[x].p1!=2)
	 putpixel(j+286+pm,i+192,pole[x].p1);
       if (pole[x].p2!=2)
	 putpixel(j+286+pm+1,i+192,pole[x].p2);
       x++;
     }
  stop=1;
  poloha=3;
  bpoloha=1;
}

 //------------km-----------------------
      if (frame>=20)
   {
     jf=1/(20/((clock()-a)/(float) CLK_TCK));
     sprintf(prum,"%2.1f fps",1/jf);
     frame=0;
     a=clock();
   }
   else
    frame++;
   outtextxy(640-35,2,prum);

      /*if (( (clock() - start - end) / (float) CLK_TCK) >=jf)
      {  */            //fps
	km+=rychlost*jf/3600.0;
	sprintf(skm,"%.2f Km",km);
	time=((clock() - start) / (float) CLK_TCK);
	sprintf(cas,"%02dm %02ds",(time%3600)/60,(time%3600)%60);
	//cs=1;
	//end=clock()-start;

      /*}
      else
	cs=0;   */

      /*
      pulsec=((end - start) / (float) CLK_TCK)/0.1;
      if (pulsec!=bpulsec)
      {
	km+=rychlost*0.1/3600.0;
	sprintf(skm,"%.2f Km",km);
	time=((end - start) / (float) CLK_TCK);
	sprintf(cas,"%02dm %02ds",(time%3600)/60,(time%3600)%60);
	cs=1;
      }
      else
	cs=0;
      */
      settextstyle(2,0,4);
      outtextxy(20,20,skm);
//---------cas----------------------------------
      outtextxy(20,5,cas);
//----------prumerna rychlost-------------------------------------
  // sprintf(prum,"%3.f Km\\h",km/(time/3600.0));



//panel-------------------------------------------------------------
  x=0;
  for (i=0;i<=57-1;i++)
    for (j=0;j<=118-1;j+=2)
     {
      if (paneltex[x].p1!=9)
	putpixel(j+14,i+282,paneltex[x].p1);
      if (paneltex[x].p2!=9)
	putpixel(j+15,i+282,paneltex[x].p2);
      x++;

     }

  if (max_ot>c_ot)
  {
   setfillstyle(1,1);
   setcolor(1);
   pieslice(50,310,0,(int)(270-(c_ot/(float)max_ot)*270.0),35);
  }
  settextstyle(2,0,6);
  setcolor(BLACK);
  sprintf(s,"%3d",rychlost);
  outtextxy(86,309,s);
  settextstyle(2,0,1);
  outtextxy(116,319,"Km/h");
  sprintf(s,"%5d RPM",otacky);
  settextstyle(2,0,2);
  outtextxy(90,325,s);
  if (stupen==0)
  {
    setfillstyle(1,2);
    setcolor(2);
    pieslice(94,303,0,360,6);
    setcolor(15);
    settextstyle(2,0,3);
    outtextxy(93,299,"N");
  }
  else
  {
    setfillstyle(1,1);
    setcolor(1);
    pieslice(94,303,0,360,6);
    setcolor(15);
    settextstyle(2,0,3);
    sprintf(s,"%d",stupen);
    outtextxy(93,299,s);
  }
  setcolor(0);
  setfillstyle(1,0);
  pieslice(50,310,(int)(268-(otacky/(float)max_ot)*270.0),(int)(270-(otacky/(float)max_ot)*270.0),32);
//--------------------------------------------------------------------------
 if (kbhit())
   znak=getche();


 setvisualpage(stranka);

 }
 while
   (znak!=27);
 }
 nosound();
 free((void *)konst);
 konst=NULL;
 return 0;
}
