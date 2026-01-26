/************************************************************************************
  ½sÃ¶«ü¥O: 
  proc iname=tideqc.pc userid=mr_tideqc/v8oijkybu7yauybqwo9nt7 SQLCHECK=SEMANTICS
  make -f $ORACLE_HOME/precomp/demo/proc/demo_proc.mk build EXE=tideqc OBJS=tideqc.o

  mtidediffµ{¦¡ªº¸ê®Æ³B²z­ì«h
  1.µ{¦¡©Ò»Ý°Ñ¼Æ¬° ´ú¯¸¥N½X¡B°_©l®É¶¡¡Bµ²§ô®É¶¡  stid, flag, sdate, edate
  2.³B²zªº¸ê®Æ­­©w QC­È¬° A-Z ªº¸ê®Æ
  3.³B²zªºªí®æ¸ê®Æ­­©w¬° (X)TIDE, (X)TIDE6, (X)TIDE60 
  4.¸ê®Æ¿é¥X diff ¥­§¡­È¡B¼Ð·Ç°¾®t¡A¸ê®Æµ§¼Æ

  Ver:001  2017/03/25 
-----------------------------------------------------------------------------------
  
  Ver:002  2017/09/01
  ¹w­p±N¸ê®Æ¼g¤J mrbank.stitemqc
  
  

*************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <my_global.h>
#include <my_sys.h>
#include <m_string.h>   /* for strdup() */
#include <mysql.h>
#include <my_getopt.h>
#include <math.h>


//EXEC ORACLE OPTION (RELEASE_CURSOR=YES);
//EXEC SQL WHENEVER SQLERROR DO sql_error();

/* ¥þ°ìÅÜ¼Æ«Å§i */
char  gstrSQL[2000];   /* SQL«ü¥O¦r¦êÅÜ¼Æ */
char  gDynstmt[2000];  /* SQL«ü¥O¦r¦êÅÜ¼Æ */
char  gTab[21];        /* ¸ê®Æªí®æ¦WºÙ */
char  gTabh[21];       /* ¸ê®Æªí®æ¦WºÙ */
char  gFlag[2];        /* ¸ê®ÆºX¼Ð */
char  gStid[7];        /* ´ú¯¸¥N½X */
char  gMdhn[2];        /* ³Ì¤p®É¶¡®æ¦¡ */
char  gQC[2];          /* ¸ê®Æ«~½è */
int   gDate1;          /* °_©l¤é´ÁÅÜ¼Æ */ 
int   gDate2;          /* µ²§ô¤é´ÁÅÜ¼Æ */
int   gDs1;            /* °_©l¤é´Áªº¦ì¼Æ */
int   gDs2;            /* µ²§ô¤é´Áªº¦ì¼Æ */
int   gFreq;           /* ¬I´úÀW²v */
int   gChkDate;        /* ÀË®Ö¤é´Á®æ¦¡ªºÅÜ¼Æ¡A¨ä­È¬°-1®É¡Aªí¤é´Á®æ¦¡¦³»~ */ 
int   gDateChkStatus;  /* sql_error ¹ï ¤é´ÁÀË®Öªº±Æ°£ºX¼Ð */
int   gDebug;          /* ³]©w°õ¦æª¬ªp¬O§_¬°debug¼Ò¦¡¡A·í­È¬°1®É¡A¬°debug¼Ò¦¡¡A´£¨ÑÅã¥Ü¤@¨Çdebug¸ê°T */
int   gYYYY,gMM,gDD,gHH,gMi,gSe; /*³æ¤@µ§¸ê®Æªº¦~¡B¤ë¡B¤é¡B®É¡B¤À¡B¬íÅÜ¼Æ */
int   gStitemqcnum;

int   gDmax,gDmin,gDifmx,gSd;     /* ´ú¯¸ªº³Ì¤j¡B³Ì¤p­­­È¤Î³Ì¤j®t­È,¼Ð·Ç®t­È */   
short gIdmax,gIdmin,gIdifmx,gIsd; /* ´ú¯¸ªº³Ì¤j¡B³Ì¤p­­­È¤Î³Ì¤j®t­È,¼Ð·Ç®t­È¸ê®ÆÅÜ¼ÆªºÀË¯Á */

double  *gDiff,gDiffAvg,gDiffST;
int   gDiffnum;

char  gDateStr[15];          /* Tideªí®æ ®É¶¡¦r¦ê YYYYMMDDHHMISS */
int   gTideWL;               /* Tideªí®æ ¼é°ª */
short gTideWLi;              /* Tideªí®æ ¼é°ªindex */
int   gTide[4];              /* Tide +-25,50®Éªí®æ ¼é°ª */
short gTidei[4];             /* Tide +-25,50®Éªí®æ ¼é°ªindex */


MYSQL_RES *gResult;


/* ¦Û­qµ²ºc©w¸q */
struct{ int m0,m1,m2,m3,m4,m5,m6,m7,m8,m9; }   gsTide6,gsTide6h,gsT6S50,gsT6P25,gsT6S25,gsT6P50;
struct{ short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9; } gsTide6i,gsTide6hi,gsT6S50i,gsT6P25i,gsT6S25i,gsT6P50i;

struct{ int h0,h1,h2,h3,h4,h5,h6,h7,h8,h9,h10,h11,h12,h13,h14,h15,h16,h17,h18,h19,h20,h21,h22,h23;} gsTide60,gsTide60h,gsT60[6]; 
struct{ short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9,i10,i11,i12,i13,i14,i15,i16,i17,i18,i19,i20,i21,i22,i23; } gsTide60i,gsTide60hi,gsT60i[7];

/* ¨ç¦¡«Å§i */
void fnConnectMYSQL(char *username,char *password);
//void fnConnectORACLE(char *username,char *password);
void fnCommit();
void fnSqlexit();
void fnTrim(char *s);
void fnVersion(); 

void fnPutDate(char *buf,int date1,int ds1);
void fnCompact(char *buf);
void fnCheckError(char *msg);
void fnGetTabFreq();
void fnCheckSQL(char *);
void fnGetdate(char *buf, int *date1,int *datesize);
int  fnGetNumber(char *buf);
int  fnIsDigit(char *c);
void fnErrUsage(char *msg);
void fnSetTcolumns(int date1,int date2,int ds1,int ds2); /* ³]©w¨ú±o¸ê®ÆªºSQL«ü¥O */

void fnGetData();           /* ¨ú±o¸ê®Æ¥D­n°Æµ{¦¡ */


void fnGetTidePS();         /* ¨ú±oTideªí®æ«e«á25¡B50¤p®Éªº¼é¦ì¸ê®Æ */
void fnGetTide6PS();        /* ¨ú±oTide6ªí®æ«e«á25¡B50¤p®Éªº¼é¦ì¸ê®Æ */
void fnGetTide60PS();       /* ¨ú±oTide60ªí®æ«e«á25¡B50¤p®Éªº¼é¦ì¸ê®Æ */

int  fnFetchData_Tide6();   /* ¨ú±oTide6ªí®æ¸ê®ÆªºFETCH«ü¥O */
int  fnFetchData_Tide60();  /* ¨ú±oTide60ªí®æ¸ê®ÆªºFETCH«ü¥O */
int  fnFetchData_Tide();    /* ¨ú±oTideªí®æ¸ê®ÆªºFETCH«ü¥O */ 


int fnCheckDiffT();         /* Tide   ªí®æ¸ê®Æªº³sÄò©ÊÀË®Ö */  
int fnCheckDiffT6();        /* Tide6  ªí®æ¸ê®Æªº³sÄò©ÊÀË®Ö */  
int fnCheckDiffT60();       /* Tide60 ªí®æ¸ê®Æªº³sÄò©ÊÀË®Ö */  
void fnStDev();             /* ­pºâ¥­§¡­È¤Î¼Ð·Ç®t */

int fnCheckRmseT();         /* Tide   ªí®æ¸ê®ÆªºRMSE 2­¿ÀË®Ö */  
int fnCheckRmseT6();        /* Tide6  ªí®æ¸ê®ÆªºRMSE 2­¿ÀË®Ö */        
int fnCheckRmseT60();       /* Tide60 ªí®æ¸ê®ÆªºRMSE 2­¿ÀË®Ö */  

void finish_with_error(MYSQL *con);
void warn_with_error(MYSQL *con);
int fnDateAdd( int yyyymmdd,int days);
long fnHourAdd( long yymmddhh,int hours);

static char *opt_host_name = "172.16.9.71";    /* server host (default=localhost) */
static char *opt_user_name = "root";    /* username (default=login name) */
static char *opt_password = "haha971";     /* password (default=none) */
static unsigned int opt_port_num = 0; /* port number (use built-in value) */
static char *opt_socket_name = NULL;  /* socket name (use built-in value) */
static char *opt_db_name = "mrbank";      /* database name (default=none) */
static unsigned int opt_flags = CLIENT_FOUND_ROWS ;    /* connection flags (none) */
static int ask_password = 0;          /* whether to solicit password */

static MYSQL *gconn;                   /* pointer to connection handler */


/* ­pºâ¥­§¡­È¤Î¼Ð·Ç®t */
void fnStDev() {
   int i;
   int diffnum=0;
   double diffavg=0.0;
   double diffst =0.0;
   for(i=0; i<gDiffnum ; i++){
      diffavg += gDiff[i];
   }
   diffavg /= gDiffnum;

   for(i=0; i<gDiffnum ; i++){
      diffst += (gDiff[i] - diffavg)*(gDiff[i] - diffavg);
   }
   diffst /= (gDiffnum-1);
   diffst = sqrt(diffst);
   printf("diffavg=%f,diffst=%f\n",diffavg,diffst);
   
   for(i=0; i<gDiffnum ; i++){
      if (gDiff[i] < (diffavg+5*diffst)){
          gDiffAvg += gDiff[i];
          diffnum += 1;
      }    
   }
   gDiffAvg /= diffnum;

   for(i=0; i< diffnum ; i++){
      gDiffST += (gDiff[i] - gDiffAvg)*(gDiff[i] - gDiffAvg);
   }
   gDiffST /=(diffnum-1);
   gDiffST =sqrt(gDiffST);
   
   
   diffnum=0;
   for(i=0; i<gDiffnum ; i++){
      if (gDiff[i] > (gDiffAvg+6*gDiffST)){
          diffnum += 1;
      }    
   }
   gDiffnum=diffnum;   

   
}   
                                                                                                                
/*YYMMDDHH ¥[´îHours*/
long fnHourAdd( long yymmddhh,int hours) {

    struct tm time_check;
    time_t ttime;
    long ymdh;
    time_check.tm_year = yymmddhh/1000000 - 1900;
    time_check.tm_mon  = ((yymmddhh/10000) % 100) - 1;
    time_check.tm_mday = yymmddhh/100 % 100;
    time_check.tm_hour = yymmddhh % 100;
    time_check.tm_min  = 0;
    time_check.tm_sec  = 1;
    time_check.tm_isdst = -1;

    ttime=mktime(&time_check)+hours*3600;
    time_check = *localtime(&ttime);
    ymdh=(long)(time_check.tm_year+1900)*1000000+(time_check.tm_mon+1)*10000+time_check.tm_mday*100+time_check.tm_hour;
    return ymdh;

}

/*¾ã¼Æ­È¤é´ÁYYYYMMDD¥[´î*/
int fnDateAdd( int yyyymmdd,int days)
{
    struct tm time_check;
    time_t ttime;
    int ymd;
    time_check.tm_year = yyyymmdd/10000 - 1900;
    time_check.tm_mon  = ((yyyymmdd/100) % 100) - 1;
    time_check.tm_mday = yyyymmdd % 100;
    time_check.tm_hour = 0;
    time_check.tm_min  = 0;
    time_check.tm_sec  = 1;
    time_check.tm_isdst = -1;

    ttime=mktime(&time_check)+days*86400;
    time_check = *localtime(&ttime);
    ymd=(time_check.tm_year+1900)*10000+(time_check.tm_mon+1)*100+time_check.tm_mday;
    return ymd;
}

/* #@ _PRINT_ERROR_ */
static void
print_error (MYSQL *gconn, char *message)
{
  fprintf (stderr, "%s\n", message);
  if (gconn != NULL)
  {
    fprintf (stderr, "Error %u (%s): %s\n",
                    mysql_errno (gconn), mysql_sqlstate (gconn), mysql_error (gconn));
  }
}

void finish_with_error(MYSQL *con)
{
  fprintf(stderr, "%s\n", mysql_error(con));
  mysql_close(con);
  exit(1);
}

void warn_with_error(MYSQL *con)
{
  fprintf(stderr, "%s\n", mysql_error(con));
  //if (gDebug==1) 
  fnCheckSQL(gstrSQL);  
}

void fnConnectMYSQL(char *username,char *password) {
  /* initialize client library */
  if(gDebug==1) printf("init0...ok");    
  if (mysql_library_init (0, NULL, NULL))   {
     printf("mysql_library_init() failed\n");
     exit (1);
  }
  if(gDebug==1) printf("init1...ok");  
  /* initialize connection handler */
  gconn = mysql_init (NULL);
  if (gconn == NULL)        {
      printf ( "mysql_init() failed (probably out of memory)\n");
      exit (1);
  }
  if(gDebug==1) printf("init2...ok");  
  /* connect to server */
  if (mysql_real_connect (gconn, opt_host_name, opt_user_name, opt_password,
                          opt_db_name, opt_port_num, opt_socket_name, opt_flags) == NULL){
      printf ("mysql_real_connect() failed! \n");
      mysql_close (gconn);
      exit (1);
  }
  if(gDebug==1) printf("init3...ok");  
}


/*=== Tide6ªí®æ¸ê®Æ³æ¤@¸ê®Æ¦C10µ§¸ê®ÆªºRMSE 2­¿®tÀË®Ö,­Y¶W¥X¡A«h±N¸ê®ÆºX¼Ð§ó·s¬°QC='C' */ 
int fnCheckRmseT6() {
  int i;
  char strSQL[2000];  
  

     /* ²£¥Í¨ú±o¤Ñ¤å¼éªºSQL«ü¥O */
     sprintf(gstrSQL,"select min0, min1, min2,min3,min4,min5,min6,min7,min8,min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s where stid='%s' and year=%d and month=%d and day=%d and hour=%d and qc='h' ",gTabh,gStid,gYYYY,gMM,gDD,gHH);

     /* ¨ú±o¤Ñ¤å¼é¸ê®Æ */
     for (i=0;i<10;i++) *(&gsTide6hi.i0+i)=-1;     
     //EXEC SQL PREPARE statSh FROM :gstrSQL;
     //EXEC SQL DECLARE csh6 CURSOR FOR statSh;
     //EXEC SQL OPEN csh6;
     //EXEC SQL FETCH csh6 INTO :gsTide6h:gsTide6hi;
     //EXEC SQL CLOSE csh6;
     
     //if(gDebug==1) fnCheckSQL(gstrSQL);     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid,flag±ø¥ó¤§¤Ñ¤å¼é¸ê®Æ\n",gTab);
          } else {
            for (i=0;i<10;i++) {
               *(&gsTide6hi.i0+i)= row[i] ? 0 : -1 ;
               *(&gsTide6h.m0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               
     
     
     /*¤ñ¹ïgsTide6»PgsTide6h¬O§_¶W¥XRMSEªº2­¿­È*/
     for (i=0;i<10;i++) {
       
        /* ¹ê´ú¤Î¤Ñ¤å¼é³£¦³¸ê®Æ®É¤~¤ñ¹ï */ 
        if (*(&gsTide6hi.i0+i)==0 && *(&gsTide6i.i0+i)==0 ) {
          if ( abs(*(&gsTide6h.m0+i) - *(&gsTide6.m0+i)) >= 2*gSd) {
             if(gDebug==1) {
               printf("stid=%s,date=%d/%d/%d %dgsTide6h.m%d=%d,gsTide6.m%d=%d ",gStid,gYYYY,gMM,gDD,gHH,i,*(&gsTide6h.m0+i),i,*(&gsTide6.m0+i));
               printf("¹ê´ú-¤Ñ¤å¼é“F¹ï­È=%d \n",abs(*(&gsTide6h.m0+i) - *(&gsTide6.m0+i)) );
             }
             return 1; 
          }
        }
     }

  return 0;
  
}


/* Tide60ªí®æ¸ê®Æ³æ¤@¸ê®Æ¦C24µ§¸ê®ÆªºRMSE 2­¿®tÀË®Ö,­Y¶W¥X¡A«h±N¸ê®ÆºX¼Ð§ó·s¬°QC='C' */ 
int fnCheckRmseT60() {
  int i,iHH;
  char strSQL[2000];  
  

  /* »Ý¨ú gYYYY,gMM,gDD 0-23®É¸ê®Æ24µ§¨Ó¤ñ¹ï */
  /* ²£¥Í¨ú±o¤Ñ¤å¼éªºSQL«ü¥O ¦P¬° tide6ha */
  if ( strcmp(gTabh,"mrbank.tide60")==0 ) {         
     /* ²£¥Í¨ú±o¤Ñ¤å¼éªºSQL«ü¥O */
     sprintf(gstrSQL,"select hr0,hr1,hr2,hr3,hr4,hr5,hr6,hr7,hr8,hr9,hr10,hr11,hr12,hr13,hr14,hr15,hr16,hr17,hr18,hr19,hr20,hr21,hr22,hr23");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s where stid='%s' and year=%d and month=%d and day=%d and qc='h' ",gTabh,gStid,gYYYY,gMM,gDD);
     /* ¨ú±o¤Ñ¤å¼é¸ê®Æ */
     for (i=0;i<24;i++) *(&gsTide60hi.i0+i)=-1;     
     //EXEC SQL PREPARE statSh FROM :gstrSQL;
     //EXEC SQL DECLARE csh60 CURSOR FOR statSh;
     //EXEC SQL OPEN csh60;
     //EXEC SQL FETCH csh60 INTO :gsTide60h:gsTide60hi;
     //EXEC SQL CLOSE csh60;
     if(gDebug==1) fnCheckSQL(gstrSQL);
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid,flag,year,month,day=(%s,h,%d,%d,%d)±ø¥ó¤§¸ê®Æ\n",gTab,gYYYY,gMM,gDD);            
          } else {
            for (i=0;i<24;i++) {
               *(&gsTide60hi.i0+i)= row[i] ? 0 : -1 ;
               *(&gsTide60h.h0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }                    

     /*¤ñ¹ïgsTide60»PgsTide60h¬O§_¶W¥XRMSEªº2­¿­È*/
     for (i=0;i<24;i++) {
       
        /* ¹ê´ú¤Î¤Ñ¤å¼é³£¦³¸ê®Æ®É¤~¤ñ¹ï */ 
        if (*(&gsTide60hi.i0+i)==0 && *(&gsTide60i.i0+i)==0 ) {
          if ( abs(*(&gsTide60h.h0+i) - *(&gsTide60.h0+i)) >= 2*gSd) {
             if(gDebug==1) {
               printf("stid=%s,date=%d/%d/%d gsTide60h.h%d=%d,gsTide60.h%d=%d ",gStid,gYYYY,gMM,gDD,i,*(&gsTide60h.h0+i),i,*(&gsTide60.h0+i));
               printf("¹ê´ú-¤Ñ¤å¼é“F¹ï­È=%d \n",abs(*(&gsTide60h.h0+i) - *(&gsTide60.h0+i)) );
             }
             return 1; 
          }
        }
     }
  } 
  else if (strcmp(gTabh,"mrbank.tide6")==0 || strcmp(gTabh,"mrbank.tide6ha")==0 ) {  
     for(iHH=0;iHH<24;iHH++) {
        gHH=iHH; 
        sprintf(gstrSQL,"select min0,min1,min2,min3,min4,min5,min6,min7,min8,min9 ");
        sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and year=%d and month=%d and day=%d and hour=%d and qc='h' ",gTabh,gStid,gYYYY,gMM,gDD,gHH);
        /* ¨ú±o¤Ñ¤å¼é¸ê®Æ */
        for (i=0;i<10;i++) *(&gsTide6hi.i0+i)=-1;     
        //EXEC SQL PREPARE statSh FROM :gstrSQL;
        //EXEC SQL DECLARE csh6a CURSOR FOR statSh;
        //EXEC SQL OPEN csh6a;
        //EXEC SQL FETCH csh6a INTO :gsTide6h:gsTide6hi;
        // EXEC SQL CLOSE csh6a;
        if(gDebug==1) fnCheckSQL(gstrSQL);
        if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
          MYSQL_RES *result = mysql_store_result(gconn);
          if (result == NULL) warn_with_error(gconn); else {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row==NULL) {
            //if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid,flag±ø¥ó¤§¸ê®Æ\n",gTab);              
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid,flag,year,month,day,hour=(%s,h,%d,%d,%d,%d)±ø¥ó¤§¸ê®Æ\n",gTab,gYYYY,gMM,gDD);                        
            } else {
              for (i=0;i<24;i++) {
                 *(&gsTide6hi.i0+i)= row[i] ? 0 : -1 ;
                 *(&gsTide6h.m0+i)=atoi( row[i] ? row[i] : "0") ;
              }
            }
          }
          mysql_free_result(result);
        }                            
        
        
        /*¤ñ¹ïgsTide60»PgsTide6h¬O§_¶W¥XRMSEªº2­¿­È*/                
     
        /* ¹ê´ú¤Î¤Ñ¤å¼é³£¦³¸ê®Æ®É¤~¤ñ¹ï */ 
        if (*(&gsTide6hi.i0)==0 && *(&gsTide60i.i0+iHH)==0 ) {
           if ( abs(*(&gsTide6h.m0) - *(&gsTide60.h0+iHH)) >= 2*gSd) {
              if(gDebug==1) {
                printf("stid=%s,date=%d/%d/%d %dgsTide6h.m%d=%d,gsTide6.m%d=%d ",gStid,gYYYY,gMM,gDD,gHH,i,*(&gsTide6h.m0),i,*(&gsTide60.h0+iHH));
                printf("¹ê´ú-¤Ñ¤å¼é“F¹ï­È=%d \n",abs(*(&gsTide6h.m0) - *(&gsTide60.h0+iHH)) );
              }
              return 1; 
           }
        }      
     } 
  }
   
  return 0;
  
}

/* Tideªí®æ¸ê®Æ³æ¤@¸ê®ÆªºRMSE 2­¿®tÀË®Ö,­Y¶W¥X¡A«h±N¸ê®ÆºX¼Ð§ó·s¬°QC='C' */ 
int fnCheckRmseT() {
  int i;
  int   *pT6;
  short *pT6i;
  char strSQL[2000];  
  
  pT6= &gsTide6h.m0;     
  pT6i = &gsTide6hi.i0;

     /* ²£¥Í¨ú±o¤Ñ¤å¼éªºSQL«ü¥O */
     sprintf(gstrSQL,"select min0,min1,min2,min3,min4,min5,min6,min7,min8,min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and year=%d and month=%d and day=%d and hour=%d and qc='h' ",gTabh,gStid,gYYYY,gMM,gDD,gHH);

     /* ¨ú±o¤Ñ¤å¼é¸ê®Æ */
     for (i=0;i<10;i++) *(&gsTide6hi.i0+i)=-1;     
    // EXEC SQL PREPARE statSh FROM :gstrSQL;
    // EXEC SQL DECLARE csh0 CURSOR FOR statSh;
    // EXEC SQL OPEN csh0;
    // EXEC SQL FETCH csh0 INTO :gsTide6h:gsTide6hi;
    // EXEC SQL CLOSE csh0;
     
     /*¤ñ¹ïgsTide»PgsTide6h¬O§_¶W¥XRMSEªº2­¿­È*/


  return 0;
  
}


/* Tideªí®æ³æµ§¸ê®Æ³sÄò©ÊÀË¬d°Æµ{¦¡,­Y¶W¥X¡A«h±N¸ê®ÆºX¼Ð§ó·s¬°QC='B' */ 
int fnCheckDiffT() 
{  
  int a1,a2,b1,b2;
  double diff;
  int   pT,pTS50,pTS25, pTP25, pTP50;
  short pTi,pTS50i,pTS25i, pTP25i, pTP50i;
  char strSQL[2000];  

  
  /* pT ¬°ÀË´ú®É¶¡ªº¼é¦ì­ÈÅÜ¼Æ,pTS50,pTS25,pTP25,pTP50 ¬°-50,-25,+25,+50hr®É¨èªº¼é¦ì­ÈÅÜ¼Æ */
  pT    = gTideWL;       pTi= gTideWLi;
  pTS50 = gTide[0];   pTS50i= gTidei[0];
  pTS25 = gTide[1];   pTS25i= gTidei[1];
  pTP25 = gTide[2];   pTP25i= gTidei[2];
  pTP50 = gTide[3];   pTP50i= gTidei[3];    

  /*³æÂI ³sÄò©Ê®t­È­pºâ¤ÎÀË®Ö */     
  diff=0.0;       
  /* ÀË®ÖÂIªº¸ê®Æ»Ý¤£¬°NULL®É¤~»Ý­pºâ */        
  if ( pTi != -1 ) {
     /* ³]©wa1,a2,b1,b2 °Ñ¼Æ­È */
     if ( pTS50i != -1 ) { a1=-1; diff  = a1*pTS50;} else  a1=0; 
     if ( pTS25i != -1 ) { b1=4 ; diff += b1*pTS25;} else  b1=0; 
     if ( pTP25i != -1 ) { b2=4 ; diff += b2*pTP25;} else  b2=0;
     if ( pTP50i != -1 ) { a2=-1; diff += a2*pTP50;} else  a2=0; 

     /* ¥|­Ó°Ñ¦ÒÂIªº°Ñ¼Æ§¡¤£¬°¹s®É¤~­pºâ */
     if ( (a1+b1+a2+b2) != 0 ) {
        diff= pT-diff/(a1+b1+a2+b2);
        if (diff < 0 ) diff = -1.0 * diff;  /* ¨úµ´¹ï­È */
        if (gDebug==1) printf("(»~®t¶q³Ì¤j­È,»~®t­È)==(%d,%f)\n",gDifmx,diff);
        if (diff > gDifmx) return 1;      
     }   
     else if(gDebug==1) printf("a1+b1+a2+b2=0 ²¤¹L°õ¦æ»~®t¶qÀË®Ö!\n");

  }  /* end if */                 
  return 0;

}

/* Tide60ªí®æ³æµ§¸ê®Æ»~®t­ÈÀË¬d°Æµ{¦¡,­Y¶W¥X¡A«h±N¸ê®ÆºX¼Ð§ó·s¬°QC='B' */ 
int fnCheckDiffT60() 
{  
  int a1,a2,b1,b2;
  double diff;
  int i;
  int   *pT,*pTS50,*pTS25, *pTP25, *pTP50;
  short *pTi,*pTS50i,*pTS25i, *pTP25i, *pTP50i;
  char strSQL[2000];  

  
  /* ·í¸ê®Æªí¬°mrbank.tide60®É  ¤@¦Cªº³Ì¤p®É¶¡³æ¦ì¬°®É */
  /* ÀË´úÂIªº¼é¦ì­ÈÅÜ¼Æ¡ApTS50,pTS25,pTP25,pTP50¬°-50,-25,+25,+50hr®É¨èªº¼é¦ì­ÈÅÜ¼Æ */
  pT    = &gsTide60.h0;      pTi= &gsTide60i.i0;
  pTS50 = &gsT60[0].h0;   pTS50i= &gsT60i[0].i0;
  pTS25 = &gsT60[1].h0;   pTS25i= &gsT60i[1].i0;
  pTP25 = &gsT60[2].h0;   pTP25i= &gsT60i[2].i0;
  pTP50 = &gsT60[3].h0;   pTP50i= &gsT60i[3].i0;
    

  /*hr0..hr239 »~®t­È­pºâ¤ÎÀË®Ö */     
  for (i=0;i<24;i++) {  
      diff=0.0;       
      /* ÀË®ÖÂIªº¸ê®Æ»Ý¤£¬°NULL®É¤~»Ý­pºâ */        
      if ( pTi[i] != -1 ) {
         if ( pTS50i[i] != -1 ) { a1=-1; diff  = a1*pTS50[i];} else  a1=0; 
         if ( pTS25i[i] != -1 ) { b1=4 ; diff += b1*pTS25[i];} else  b1=0; 
         if ( pTP25i[i] != -1 ) { b2=4 ; diff += b2*pTP25[i];} else  b2=0;
         if ( pTP50i[i] != -1 ) { a2=-1; diff += a2*pTP50[i];} else  a2=0; 

         /* ¥|­Ó°Ñ¦ÒÂIªº°Ñ¼Æ§¡¤£¬°¹s®É¤~­pºâ */
         if ( (a1+b1+a2+b2) != 0 ) {
            diff= pT[i]-diff/(a1+b1+a2+b2);
            if (diff < 0 ) diff = -1.0 * diff;
            if (gDebug==1)  printf("hr%d=>gDifmx=%d,diff=%f,pT=%d,-50=%d:%d,-25=%d:%d,+25=%d:%d,+50=%d:%d\n",i,gDifmx,diff,pT[i],pTS50[i],pTS50i[i],pTS25[i],pTS25i[i],pTP25[i],pTP25i[i],pTP50[i],pTP50i[i]);        
            if (diff > gDifmx) return 1;           
         } 
      }  
  }
  return 0;
}

/* Tide6ªí®æ³æµ§¸ê®Æ»~®t¶qÀË®Ö°Æµ{¦¡ */
int fnCheckDiffT6() 
{  
  int a1,a2,b1,b2;
  double diff;
  int i;
  int   *pT6,*pT6S50,*pT6S25, *pT6P25, *pT6P50;
  short *pT6i,*pT6S50i,*pT6S25i, *pT6P25i, *pT6P50i;
  char strSQL[2000];  

  
  /* ·í¸ê®Æªí¬°mrbank.tide6®É  ¤@¦Cªº³Ì¤p®É¶¡³æ¦ì¬°®É */

  pT6    = &gsTide6.m0;     pT6i = &gsTide6i.i0;
  pT6S50 = &gsT6S50.m0;   pT6S50i= &gsT6S50i.i0;
  pT6S25 = &gsT6S25.m0;   pT6S25i= &gsT6S25i.i0;
  pT6P25 = &gsT6P25.m0;   pT6P25i= &gsT6P25i.i0;
  pT6P50 = &gsT6P50.m0;   pT6P50i= &gsT6P50i.i0;
    

  /*min0..min9 ³sÄò©Ê®t­È­pºâ¤ÎÀË®Ö */     
  for (i=0;i<10;i++) {  
      diff=0.0;       
      /* ÀË®ÖÂIªº¸ê®Æ»Ý¤£¬°NULL®É¤~»Ý­pºâ */        
      if ( pT6i[i] != -1 ) {
         if ( pT6S50i[i] != -1 ) { a1=-1; diff  = a1*pT6S50[i];} else  a1=0; 
         if ( pT6S25i[i] != -1 ) { b1=4 ; diff += b1*pT6S25[i];} else  b1=0; 
         if ( pT6P25i[i] != -1 ) { b2=4 ; diff += b2*pT6P25[i];} else  b2=0;
         if ( pT6P50i[i] != -1 ) { a2=-1; diff += a2*pT6P50[i];} else  a2=0; 

         /* ¥|­Ó°Ñ¦ÒÂIªº°Ñ¼Æ§¡¤£¬°¹s®É¤~­pºâ */
         if ( (a1+b1+a2+b2) !=0 ) {
            //printf("diff=%f,a1...b2=%d\n",diff,(a1+b1+a2+b2)  ) ;
            diff= pT6[i]-diff/(a1+b1+a2+b2);
            //printf("diff=%f,a1...b2=%d\n",diff,(a1+b1+a2+b2)  ) ;            
            if (diff < 0 ) diff = -1.0 * diff;            
            gDiff[gDiffnum]=diff;
            //printf("yyymmddhh=%04d%02d%02d%02d,i=%d,%d,pT6[i]=%d,pT6S50[i]=%d,pT6S25[i]=%d,pT6P25[i]=%d,pT6P50[i]=%d,diff=%f\n",gYYYY,gMM,gDD,gHH,i,gDiffnum,pT6[i],pT6S50[i],pT6S25[i],pT6P25[i],pT6P50[i],gDiff[gDiffnum]);
            gDiffnum=gDiffnum+1;                                                   
         } 
         else diff=9999;
         printf("%04d%02d%02d%02d%02d,%d,%f\n",gYYYY,gMM,gDD,gHH,i*6,pT6[i],diff);
      }  
  }
  return 0;

}
   
/* ===¨ú±oTideªí®æ«e«á25¡B50¤p®Éªº¼é¦ì¸ê®Æ */
void fnGetTidePS() {
     double d50,d25;
     d50=2.0833333;
     d25=1.0416666; 

     /* ¨Ì gTab,gStid,gDateStr ¨ú±o«e«á25,50¤p®Éªº¸ê®Æ */
     /* ±N ¼é¦ì­È¯Á¤Þ³]¬° -1 */
     gTidei[0]=-1; gTidei[1]=-1; gTidei[2]=-1; gTidei[3]=-1;  

     if(gDebug==1) printf("¨ú±oTideªí®æ«e«á25¡B50¤p®Éªº¼é¦ì¸ê®Æ\n");

     /* ²£¥Í¨ú±o -50¤p®É ªºSQL«ü¥O */
     sprintf(gstrSQL,"select wl from %s a where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL -50 HOUR) and QC>='A' and QC <='Z' ",gTab,gStid,gDateStr);      
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL -50 HOUR) and QC>='A' and QC <='Z' group by stid,time having stid=a.stid and time=a.time and max(qc)=a.qc ) ",gTab,gStid,gDateStr);
             
     //EXEC SQL PREPARE statTS50 FROM :gstrSQL;
     //EXEC SQL DECLARE csTS50 CURSOR FOR statTS50;
     //EXEC SQL OPEN csTS50;
     //EXEC SQL FETCH csTS50 INTO :gTide[0]:gTidei[0];
     //EXEC SQL CLOSE csTS50;
     
     //if(gDebug==1) fnCheckSQL(gstrSQL);    
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid -50hr±ø¥ó¤§¸ê®Æ\n",gTab);            
          } else {
            gTidei[0]= row[0] ? 0 : -1 ;
            gTide[0]=atoi( row[0] ? row[0] : "0") ;          
          }
        }
        mysql_free_result(result);
     }                         

     /* ²£¥Í¨ú±o -25¤p®É ªºSQL«ü¥O */
     sprintf(gstrSQL,"select wl from %s a where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL -25 HOUR) and QC>='A' and QC <='Z' ",gTab,gStid,gDateStr);      
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL -25 HOUR) and QC>='A' and QC <='Z' group by stid,time having stid=a.stid and time=a.time and max(qc)=a.qc ) ",gTab,gStid,gDateStr);     
         
     //EXEC SQL PREPARE statTS25 FROM :gstrSQL;
     //EXEC SQL DECLARE csTS25 CURSOR FOR statTS25;
     //EXEC SQL OPEN csTS25;
     //EXEC SQL FETCH csTS25 INTO :gTide[1]:gTidei[1];
     //EXEC SQL CLOSE csTS25;
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid -25 hr±ø¥ó¤§¸ê®Æ\n",gTab);                        
          } else {
            gTidei[1]= row[0] ? 0 : -1 ;
            gTide[1]=atoi( row[0] ? row[0] : "0") ;          
          }
        }
        mysql_free_result(result);
     }                         

     /* ²£¥Í¨ú±o +25¤p®É ªºSQL«ü¥O */
     sprintf(gstrSQL,"select wl from %s a where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL 25 HOUR) and QC>='A' and QC <='Z' ",gTab,gStid,gDateStr);      
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL 25 HOUR) and QC>='A' and QC <='Z' group by stid,time having stid=a.stid and time=a.time and max(qc)=a.qc ) ",gTab,gStid,gDateStr);     
     
     //EXEC SQL PREPARE statTP25 FROM :gstrSQL;
     //EXEC SQL DECLARE csTP25 CURSOR FOR statTP25;
     //EXEC SQL OPEN csTP25;
     //EXEC SQL FETCH csTP25 INTO :gTide[2]:gTidei[2];
     //EXEC SQL CLOSE csTP25;
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid +25hr±ø¥ó¤§¸ê®Æ\n",gTab);            
          } else {
            gTidei[2]= row[0] ? 0 : -1 ;
            gTide[2]=atoi( row[0] ? row[0] : "0") ;          
          }
        }
        mysql_free_result(result);
     }                         

     /* ²£¥Í¨ú±o +50¤p®É ªºSQL«ü¥O */
     sprintf(gstrSQL,"select wl from %s a where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL 50 HOUR) and QC>='A' and QC <='Z' ",gTab,gStid,gDateStr);      
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL 50 HOUR) and QC>='A' and QC <='Z' group by stid,time having stid=a.stid and time=a.time and max(qc)=a.qc ) ",gTab,gStid,gDateStr);
         
     //EXEC SQL PREPARE statTP50 FROM :gstrSQL;
     //EXEC SQL DECLARE csTP50 CURSOR FOR statTP50;
     //EXEC SQL OPEN csTP50;
     //EXEC SQL FETCH csTP50 INTO :gTide[3]:gTidei[3];
     //EXEC SQL CLOSE csTP50;          
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            //if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid,flag±ø¥ó¤§¸ê®Æ\n",gTab);            
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid +50hr±ø¥ó¤§¸ê®Æ\n",gTab,gStid,gDateStr);                        
          } else {
            gTidei[3]= row[0] ? 0 : -1 ;
            gTide[3]=atoi( row[0] ? row[0] : "0") ;          
          }
        }
        mysql_free_result(result);
     }                         

     if(gDebug==1) printf("(-50,-25,+25,+50)=%d:%hd,%d:%hd,%d:%hd,%d:%hd\n",gTide[0],gTidei[0],gTide[1],gTidei[1],gTide[2],gTidei[2],gTide[3],gTidei[3]);
}

/* ¨ú±oTide60ªí®æ«e«á-50,-25,25,50®Éªº¼é¦ì¸ê®Æ */
void fnGetTide60PS() {
    /* ¨Ì gTab,gStid,gYY,gMM,gDD °Ñ¼Æ ¨ú±o«e«á-3,-2,-1,1,2,3¤éªº¸ê®Æ */
     long yyyymmdd; 
     int yy,mm,dd,yymmdd;
     int i,j,k;
   
     yyyymmdd=gYYYY*10000+gMM*100+gDD; 
     /* printf("yyyymmdd=%ld,gYYYY=%d\n",yyyymmddhh,gYYYY); */

     /* ±N«ü¼Ð­È³]¬°-1 */     
     for (i=0;i<24;i++) { *(&gsT60i[0].i0+i)=-1; *(&gsT60i[1].i0+i)=-1; *(&gsT60i[2].i0+i)=-1; *(&gsT60i[3].i0+i)=-1; }
      
     /* ¨ú±o -3¤éªº¦~¤ë¤é:yy,mm,dd */
     j=0;k=3;  

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'YYYY'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'MM'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'DD') into :yy,:mm,:dd from dual;
     yymmdd=fnDateAdd(yyyymmdd,-3);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* ²£¥Í¨ú±o -3¤é ªºSQL«ü¥O */
     sprintf(gstrSQL,"select hr22,hr23 from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and max(qc)=a.qc) ");
                   
     //EXEC SQL PREPARE statT60 FROM :gstrSQL;
     //EXEC SQL DECLARE csT60_0 CURSOR FOR statT60;
     //EXEC SQL OPEN csT60_0;        
     //EXEC SQL FETCH csT60_0 INTO :gsT60[0].h0:gsT60i[0].i0, :gsT60[0].h1:gsT60i[0].i1;
     //EXEC SQL CLOSE csT60_0;
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            //if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid,flag±ø¥ó¤§¸ê®Æ\n",gTab);            
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹stid -3¤é ±ø¥ó¤§¸ê®Æ\n",gTab);                        
          } else { 
            gsT60i[0].i0=  row[0] ? 0 : -1 ;
            gsT60i[0].i1=  row[1] ? 0 : -1 ;
            gsT60[0].h0=atoi( row[0] ? row[0] : "0");
            gsT60[0].h1=atoi( row[1] ? row[1] : "0");
          } 
        }
        mysql_free_result(result);
     }
     
     /* ¨ú±o -2¤éªº¦~¤ë¤é:yy,mm,dd */
     j=1;k=2;  

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'YYYY'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'MM'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'DD') into :yy,:mm,:dd from dual;
     yymmdd=fnDateAdd(yyyymmdd,-2);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* ²£¥Í¨ú±o -2¤é ªºSQL«ü¥O */
     sprintf(gstrSQL,"select hr0,hr1,hr2,hr3,hr4,hr5,hr6,hr7,hr8,hr9,hr10,hr11,hr12,hr13,hr14,hr15,hr16,hr17,hr18,hr19,hr20,hr21,hr23 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and max(qc)=a.qc) ");
         
     //EXEC SQL PREPARE statT60 FROM :gstrSQL;
     //EXEC SQL DECLARE csT60_1 CURSOR FOR statT60;
     //EXEC SQL OPEN csT60_1;
     //EXEC SQL FETCH csT60_1 INTO :gsT60[0].h2:gsT60i[0].i2, :gsT60[0].h3:gsT60i[0].i3,:gsT60[0].h4:gsT60i[0].i4, :gsT60[0].h5:gsT60i[0].i5, :gsT60[0].h6:gsT60i[0].i6, :gsT60[0].h7:gsT60i[0].i7, :gsT60[0].h8:gsT60i[0].i8, :gsT60[0].h9:gsT60i[0].i9, :gsT60[0].h10:gsT60i[0].i10, :gsT60[0].h11:gsT60i[0].i11, :gsT60[0].h12:gsT60i[0].i12, :gsT60[0].h13:gsT60i[0].i13, :gsT60[0].h14:gsT60i[0].i14, :gsT60[0].h15:gsT60i[0].i15, :gsT60[0].h16:gsT60i[0].i16, :gsT60[0].h17:gsT60i[0].i17, :gsT60[0].h18:gsT60i[0].i18, :gsT60[0].h19:gsT60i[0].i19, :gsT60[0].h20:gsT60i[0].i20, :gsT60[0].h21:gsT60i[0].i21, :gsT60[0].h22:gsT60i[0].i22, :gsT60[0].h23:gsT60i[0].i23, :gsT60[1].h0:gsT60i[1].i0;    
     //EXEC SQL CLOSE csT60_1;
     
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL -2¤é ±ø¥ó¤§¸ê®Æ\n",gTab);            
          } else {
            for (i=0;i<22;i++) {
               *(&gsT60i[0].i2+i)= row[i] ? 0 : -1 ;
               *(&gsT60[0].h2+i)=atoi( row[i] ? row[i] : "0") ;
            }
            gsT60i[1].i0=  row[22] ? 0 : -1 ;
            gsT60[1].h0=atoi( row[22] ? row[22] : "0");
           
          } 
        }
        mysql_free_result(result);
     }     
     

     /* ¨ú±o -1¤éªº¦~¤ë¤é:yy,mm,dd */
     j=2;k=1;  

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'YYYY'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'MM'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')-:k,'DD') into :yy,:mm,:dd from dual;
     yymmdd=fnDateAdd(yyyymmdd,-1);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* ²£¥Í¨ú±o -1¤é ªºSQL«ü¥O */
     sprintf(gstrSQL,"select a.hr0,a.hr1,a.hr2,a.hr3,a.hr4,a.hr5,a.hr6,a.hr7,a.hr8,a.hr9,a.hr10,a.hr11,a.hr12,a.hr13,a.hr14,a.hr15,a.hr16,a.hr17,a.hr18,a.hr19,a.hr20,a.hr21,a.hr22 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s  where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and max(qc)=a.qc) ");
    
     //EXEC SQL PREPARE statT60 FROM :gstrSQL;
     //EXEC SQL DECLARE csT60_2 CURSOR FOR statT60;
     //EXEC SQL OPEN csT60_2;
     //EXEC SQL FETCH csT60_2 INTO :gsT60[1].h1:gsT60i[1].i1,:gsT60[1].h2:gsT60i[1].i2, :gsT60[1].h3:gsT60i[1].i3,:gsT60[1].h4:gsT60i[1].i4, :gsT60[1].h5:gsT60i[1].i5, :gsT60[1].h6:gsT60i[1].i6, :gsT60[1].h7:gsT60i[1].i7, :gsT60[1].h8:gsT60i[1].i8, :gsT60[1].h9:gsT60i[1].i9, :gsT60[1].h10:gsT60i[1].i10, :gsT60[1].h11:gsT60i[1].i11, :gsT60[1].h12:gsT60i[1].i12, :gsT60[1].h13:gsT60i[1].i13, :gsT60[1].h14:gsT60i[1].i14, :gsT60[1].h15:gsT60i[1].i15, :gsT60[1].h16:gsT60i[1].i16, :gsT60[1].h17:gsT60i[1].i17, :gsT60[1].h18:gsT60i[1].i18, :gsT60[1].h19:gsT60i[1].i19, :gsT60[1].h20:gsT60i[1].i20, :gsT60[1].h21:gsT60i[1].i21, :gsT60[1].h22:gsT60i[1].i22, :gsT60[1].h23:gsT60i[1].i23;
     //EXEC SQL CLOSE csT60_2;
     
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹ -1¤é ±ø¥ó¤§¸ê®Æ\n",gTab);            
          } else { 
            for (i=0;i<23;i++) {
               *(&gsT60i[1].i1+i)= row[i] ? 0 : -1 ;
               *(&gsT60[1].h1+i)=atoi( row[i] ? row[i] : "0") ;
            }
          } 
        }
        mysql_free_result(result);
     }     
     
     /* ¨ú±o +1¤éªº¦~¤ë¤é:yy,mm,dd */
     j=3;k=1;  

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'YYYY'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'MM'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'DD') into :yy,:mm,:dd from dual;
     yymmdd=fnDateAdd(yyyymmdd,1);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* ²£¥Í¨ú±o +1¤é ªºSQL«ü¥O */
     sprintf(gstrSQL,"select a.hr1,a.hr2,a.hr3,a.hr4,a.hr5,a.hr6,a.hr7,a.hr8,a.hr9,a.hr10,a.hr11,a.hr12,a.hr13,a.hr14,a.hr15,a.hr16,a.hr17,a.hr18,a.hr19,a.hr20,a.hr21,a.hr22,a.hr23 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s  where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and max(qc)=a.qc) ");
    
     //EXEC SQL PREPARE statT60 FROM :gstrSQL;
     //EXEC SQL DECLARE csT60_3 CURSOR FOR statT60;
     //EXEC SQL OPEN csT60_3;
     //EXEC SQL FETCH csT60_3 INTO :gsT60[2].h0:gsT60i[2].i0,:gsT60[2].h1:gsT60i[2].i1,:gsT60[2].h2:gsT60i[2].i2, :gsT60[2].h3:gsT60i[2].i3,:gsT60[2].h4:gsT60i[2].i4, :gsT60[2].h5:gsT60i[2].i5, :gsT60[2].h6:gsT60i[2].i6, :gsT60[2].h7:gsT60i[2].i7, :gsT60[2].h8:gsT60i[2].i8, :gsT60[2].h9:gsT60i[2].i9, :gsT60[2].h10:gsT60i[2].i10, :gsT60[2].h11:gsT60i[2].i11, :gsT60[2].h12:gsT60i[2].i12, :gsT60[2].h13:gsT60i[2].i13, :gsT60[2].h14:gsT60i[2].i14, :gsT60[2].h15:gsT60i[2].i15, :gsT60[2].h16:gsT60i[2].i16, :gsT60[2].h17:gsT60i[2].i17, :gsT60[2].h18:gsT60i[2].i18, :gsT60[2].h19:gsT60i[2].i19, :gsT60[2].h20:gsT60i[2].i20, :gsT60[2].h21:gsT60i[2].i21, :gsT60[2].h22:gsT60i[2].i22;
     //EXEC SQL CLOSE csT60_3;
     
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹ +1¤é ±ø¥ó¤§¸ê®Æ\n",gTab);            
          } else { 
            for (i=0;i<23;i++) {
               *(&gsT60i[2].i0+i)= row[i] ? 0 : -1 ;
               *(&gsT60[2].h0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          } 
        }
        mysql_free_result(result);
     }          

     /* ¨ú±o +2¤éªº¦~¤ë¤é:yy,mm,dd */
     j=4;k=2;  

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'YYYY'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'MM'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'DD') into :yy,:mm,:dd from dual;
     yymmdd=fnDateAdd(yyyymmdd,2);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* ²£¥Í¨ú±o +2¤é ªºSQL«ü¥O */
     sprintf(gstrSQL,"select a.hr0,a.hr2,a.hr3,a.hr4,a.hr5,a.hr6,a.hr7,a.hr8,a.hr9,a.hr10,a.hr11,a.hr12,a.hr13,a.hr14,a.hr15,a.hr16,a.hr17,a.hr18,a.hr19,a.hr20,a.hr21,a.hr22,a.hr23 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s  where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and max(qc)=a.qc) ");
    
     //EXEC SQL PREPARE statT60 FROM :gstrSQL;
     //EXEC SQL DECLARE csT60_4 CURSOR FOR statT60;
     //EXEC SQL OPEN csT60_4;
     //EXEC SQL FETCH csT60_4 INTO :gsT60[2].h23:gsT60i[2].i23,:gsT60[3].h0:gsT60i[3].i0,:gsT60[3].h1:gsT60i[3].i1,:gsT60[3].h2:gsT60i[3].i2, :gsT60[3].h3:gsT60i[3].i3,:gsT60[3].h4:gsT60i[3].i4, :gsT60[3].h5:gsT60i[3].i5, :gsT60[3].h6:gsT60i[3].i6, :gsT60[3].h7:gsT60i[3].i7, :gsT60[3].h8:gsT60i[3].i8, :gsT60[3].h9:gsT60i[3].i9, :gsT60[3].h10:gsT60i[3].i10, :gsT60[3].h11:gsT60i[3].i11, :gsT60[3].h12:gsT60i[3].i12, :gsT60[3].h13:gsT60i[3].i13, :gsT60[3].h14:gsT60i[3].i14, :gsT60[3].h15:gsT60i[3].i15, :gsT60[3].h16:gsT60i[3].i16, :gsT60[3].h17:gsT60i[3].i17, :gsT60[3].h18:gsT60i[3].i18, :gsT60[3].h19:gsT60i[3].i19, :gsT60[3].h20:gsT60i[3].i20, :gsT60[3].h21:gsT60i[3].i21;
     //EXEC SQL CLOSE csT60_4;

     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹ +2¤é ±ø¥ó¤§¸ê®Æ\n",gTab);            
          } else { 
            gsT60i[2].i23= row[0] ? 0 : -1 ;
            gsT60[2].h23=atoi( row[0] ? row[0] : "0") ;          
            for (i=0;i<22;i++) {
               *(&gsT60i[3].i0+i)= row[i+1] ? 0 : -1 ;
               *(&gsT60[3].h0+i)=atoi( row[i+1] ? row[i+1] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               

     /* ¨ú±o +3¤éªº¦~¤ë¤é:yy,mm,dd */
     j=5;k=3;  

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'YYYY'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'MM'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'DD') into :yy,:mm,:dd from dual;
     yymmdd=fnDateAdd(yyyymmdd,3);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* ²£¥Í¨ú±o +3¤é ªºSQL«ü¥O */
     sprintf(gstrSQL,"select a.hr0,a.hr1 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s  where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and max(qc)=a.qc) ");
         
     //EXEC SQL PREPARE statT60 FROM :gstrSQL;
     //EXEC SQL DECLARE csT60_5 CURSOR FOR statT60;
     //EXEC SQL OPEN csT60_5;
     //EXEC SQL FETCH csT60_5 INTO :gsT60[3].h22:gsT60i[3].i22, :gsT60[3].h23:gsT60i[3].i23 ;
     //EXEC SQL CLOSE csT60_5;

     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹ +3¤é ±ø¥ó¤§¸ê®Æ\n",gTab);            
          } else {
            gsT60i[3].i22= row[0] ? 0 : -1 ;
            gsT60[3].h22=atoi( row[0] ? row[0] : "0") ;          
            gsT60i[3].i23= row[1] ? 0 : -1 ;
            gsT60[3].h23=atoi( row[1] ? row[1] : "0") ;                                 
          } 
        }
        mysql_free_result(result);
     }                         
}


/* ¨ú±oTide6ªí®æ«e«á25¡B50¤p®Éªº¼é¦ì¸ê®Æ */
void fnGetTide6PS() {
    /* ¨Ì gTab,gStid,gYY,gMM,gDD,gHH °Ñ¼Æ ¨ú±o«e«á25,50¤p®Éªº¸ê®Æ */
     long yyyymmddhh,ymdh; 
     int yy,mm,dd,hh;
     double d50,d25;
     d50=2.0833333;
     d25=1.0416666;
     int i;
     int m0,m1,m2,m3,m4,m5,m6,m7,m8,m9;
     short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9; 
   
     yyyymmddhh=gYYYY*1000000+gMM*10000+gDD*100+gHH; 
     ymdh=fnHourAdd(yyyymmddhh,-50);
     yy=ymdh/1000000;mm=(ymdh/10000) % 100; dd=(ymdh/100) % 100; hh=ymdh % 100;
     /* printf("yyyymmddhh=%ld,gYYYY=%d\n",yyyymmddhh,gYYYY); */
     


     /* ¥ý¨ú±o -50hr®Éªº¦~¤ë¤é®É:yy,mm,dd,hh */
     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')- :d50,'YYYY'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')- :d50,'MM'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')- :d50,'DD'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')- :d50,'HH24') into :yy,:mm,:dd,:hh from dual;
     /* printf ("%ld -50 hour => year=%d,month=%d,day=%d,hour=%d \n",yyyymmddhh,yy,mm,dd,hh);  */

     /* ²£¥Í¨ú±o -50hr®ÉªºSQL«ü¥O */
     sprintf(gstrSQL,"select a.min0,a.min1,a.min2,a.min3,a.min4,a.min5,a.min6,a.min7,a.min8,a.min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day,hour having stid=a.stid and year=a.year and month=a.month and day=a.day and hour=a.hour and max(qc)=a.qc ) ");

     /* ±N«ü¼Ð­È³]¬°-1 */     
     for (i=0;i<10;i++) *(&gsT6S50i.i0+i)=-1;     
     //EXEC SQL PREPARE statS50 FROM :gstrSQL;
     //EXEC SQL DECLARE cs50 CURSOR FOR statS50;
     //EXEC SQL OPEN cs50;
     //EXEC SQL FETCH cs50 INTO :gsT6S50:gsT6S50i;
     //EXEC SQL CLOSE cs50;
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹ -50hr ±ø¥ó¤§¸ê®Æ\n",gTab);            
            for (i=0;i<10;i++) {
               *(&gsT6S50i.i0+i)=  -1 ;
               *(&gsT6S50.m0+i)= 0 ;            
            }   
          } else {
            for (i=0;i<10;i++) {
               *(&gsT6S50i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT6S50.m0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               
     
     

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')- :d25,'YYYY'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')- :d25,'MM'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')- :d25,'DD'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')- :d25,'HH24') into :yy,:mm,:dd,:hh from dual;     
     /* printf ("%ld -25 hour => year=%d,month=%d,day=%d,hour=%d \n",yyyymmddhh,yy,mm,dd,hh);  */
     ymdh=fnHourAdd(yyyymmddhh,-25);
     yy=ymdh/1000000;mm=(ymdh/10000) % 100; dd=(ymdh/100) % 100; hh=ymdh % 100;

     /* ²£¥Í¨ú±o -25hr®ÉªºSQL«ü¥O */
     sprintf(gstrSQL,"select a.min0,a.min1,a.min2,a.min3,a.min4,a.min5,a.min6,a.min7,a.min8,a.min9 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day,hour having stid=a.stid and year=a.year and month=a.month and day=a.day and hour=a.hour and max(qc)=a.qc ) ");

     /* ±N«ü¼Ð­È³]¬°-1 */     
     for (i=0;i<10;i++) *(&gsT6S25i.i0+i)=-1; 
     //EXEC SQL PREPARE statS25 FROM :gstrSQL;
     //EXEC SQL DECLARE cs25 CURSOR FOR statS25;
     //EXEC SQL OPEN cs25;
     //EXEC SQL FETCH cs25 INTO :gsT6S25:gsT6S25i;
     //EXEC SQL CLOSE cs25;     
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹ -25hr ±ø¥ó¤§¸ê®Æ\n",gTab);            
              for (i=0;i<10;i++) {
               *(&gsT6S25i.i0+i)=  -1 ;
               *(&gsT6S25.m0+i)=0 ;
             }
          } else {
            for (i=0;i<10;i++) {
               *(&gsT6S25i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT6S25.m0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')+ :d50,'YYYY'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')+ :d50,'MM'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')+ :d50,'DD'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')+ :d50,'HH24') into :yy,:mm,:dd,:hh from dual;
     /* printf ("%ld +50 hour => year=%d,month=%d,day=%d,hour=%d \n",yyyymmddhh,yy,mm,dd,hh);  */
     ymdh=fnHourAdd(yyyymmddhh,50);
     yy=ymdh/1000000;mm=(ymdh/10000) % 100; dd=(ymdh/100) % 100; hh=ymdh % 100;

     /* ²£¥Í¨ú±o +50hr®ÉªºSQL«ü¥O */
     sprintf(gstrSQL,"select a.min0 ,a.min1 ,a.min2 ,a.min3 ,a.min4,a.min5,a.min6,a.min7,a.min8,a.min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day,hour having stid=a.stid and year=a.year and month=a.month and day=a.day and hour=a.hour and max(qc)=a.qc ) ");


     /* ±N«ü¼Ð­È³]¬°-1 */     
     for (i=0;i<10;i++) *(&gsT6P50i.i0+i)=-1; 
     //EXEC SQL PREPARE statP50 FROM :gstrSQL;
     //EXEC SQL DECLARE cp50 CURSOR FOR statP50;
     //EXEC SQL OPEN cp50;
     //EXEC SQL FETCH cp50 INTO :gsT6P50:gsT6P50i;
     //EXEC SQL CLOSE cp50;
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹+50hr±ø¥ó¤§¸ê®Æ\n",gTab);            
            for (i=0;i<10;i++) {
               *(&gsT6P50i.i0+i)= -1 ;
               *(&gsT6P50.m0+i)=0 ;               
            }            
          } else {
            for (i=0;i<10;i++) {
               *(&gsT6P50i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT6P50.m0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')+ :d25,'YYYY'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')+ :d25,'MM'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')+ :d25,'DD'), TO_CHAR(TO_DATE(:yyyymmddhh,'YYYYMMDDHH24')+ :d25,'HH24') into :yy,:mm,:dd,:hh from dual;
     /* printf ("%ld +25 hour => year=%d,month=%d,day=%d,hour=%d \n",yyyymmddhh,yy,mm,dd,hh);  */
     ymdh=fnHourAdd(yyyymmddhh,25);
     yy=ymdh/1000000;mm=(ymdh/10000) % 100; dd=(ymdh/100) % 100; hh=ymdh % 100;

     /* ²£¥Í¨ú±o +25hr®ÉªºSQL«ü¥O */
     sprintf(gstrSQL,"select a.min0,a.min1,a.min2,a.min3,a.min4,a.min5,a.min6,a.min7,a.min8,a.min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day,hour having stid=a.stid and year=a.year and month=a.month and day=a.day and hour=a.hour and max(qc)=a.qc ) ");


     /* ±N«ü¼Ð­È³]¬°-1 */          
     for (i=0;i<10;i++) *(&gsT6P25i.i0+i)=-1; 
     //EXEC SQL PREPARE statP25 FROM :gstrSQL;
     //EXEC SQL DECLARE cp25 CURSOR FOR statP25;
     //EXEC SQL OPEN cp25;
     //EXEC SQL FETCH cp25 INTO :gsT6P25:gsT6P25i;
     //EXEC SQL CLOSE cp25;
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s¸ê®Æªí¤¤µL¦¹ +25hr ±ø¥ó¤§¸ê®Æ\n",gTab);            
            for (i=0;i<10;i++) {
               *(&gsT6P25i.i0+i)= -1 ;
               *(&gsT6P25.m0+i)= 0 ;               
            }   
          } else {
            for (i=0;i<10;i++) {
               *(&gsT6P25i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT6P25.m0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               
     
}

/* ¼é¦ì¸ê®ÆªºSQL»yªk²£¥Í°Æµ{¦¡ */
void fnSetTcolumns(int date1,int date2,int ds1,int ds2)

{   int i,j,m;
    char sdate[8],edate[8];

    /* ­Y¸ê®Æªí¬°mrbank.tide6 ®É */ 
    if (strcmp(gTab,"mrbank.tide6") == 0 || strcmp(gTab,"mrbank.xtide6") == 0) {

      strcpy(gDynstmt,"select a.stid,a.qc,a.year,a.month,a.day,a.hour");
      for(j=10,i=0; i<j; sprintf(gDynstmt+strlen(gDynstmt),",a.min%d",i++));
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join ( select stid,max(qc) as qc,year,month,day,hour from %s where stid='%s' and qc>='A' and qc <='Z' ",gTab,gTab,gStid);

      /* ¥[¤J¤é´Á±ø¥ó */   
      if (date1==date2)
         fnPutDate("=",date1,ds1);
      else {
         fnPutDate(">=",date1,ds1);
         fnPutDate("<=",date2,ds2);
      }
     
      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,year,month,day,hour) b on a.stid=b.stid and a.year=b.year and a.month=b.month and a.day=b.day and a.hour=b.hour and a.qc=b.qc ");

      /* ±Æ§Ç */
      strcat(gDynstmt," order by 1,3,4,5,6 for update");   

     /* ­Y¸ê®Æªí¬°mrbank.tide60 ®É */ 
    } else if (strcmp(gTab,"mrbank.tide60") == 0 || strcmp(gTab,"mrbank.xtide60") == 0 ) {
      strcpy(gDynstmt,"select a.stid,a.qc,a.year,a.month,a.day");
      for(i=0; i<24; sprintf(gDynstmt+strlen(gDynstmt),",a.hr%d",i++));
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join (select stid,max(qc) as qc,year,month,day from %s where stid='%s' and qc>='A' and qc <='Z' ",gTab,gTab,gStid);

      /* ¥[¤J¤é´Á±ø¥ó */   
      if (date1==date2)
         fnPutDate("=",date1,ds1);
      else {
         fnPutDate(">=",date1,ds1);
         fnPutDate("<=",date2,ds2);
      }
      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,year,month,day ) b on a.stid=b.stid and a.year=b.year and a.month=b.month and a.day=b.day ");

      /* ±Æ§Ç */
      strcat(gDynstmt," order by 1,3,4,5 for update ");   
            

    /* ­Y¸ê®Æªí¬°mrbank.tide ®É */ 
    } else if (strcmp(gTab,"mrbank.tide") == 0 || strcmp(gTab,"mrbank.xtide") == 0) {

      strcpy(gDynstmt,"select a.stid,a.qc,date_format(a.time,'%Y%m%d%H%i%S') as datestr,a.wl ");
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join (select stid,time,max(qc) as qc from %s where stid='%s' and qc>='A' and qc<='Z' ",gTab,gTab,gStid);

      /* ¥[¤J¤é´Á±ø¥ó */
      if      (ds1==4) sprintf(sdate,"%4d0101",date1);
      else if (ds1==6) sprintf(sdate,"%6d01",date1);
      else if (ds1==8) sprintf(sdate,"%8d",date1);
      if      (ds2==4) sprintf(edate,"%4d0101",date2);
      else if (ds2==6) sprintf(edate,"%6d01",date2);
      else if (ds2==8) sprintf(edate,"%8d",date2+1);      
      
      sprintf(gDynstmt+strlen(gDynstmt), " and time >= str_to_date('%s' ,'%%Y%%m%%d') ",sdate);      
      if      (ds2==4) sprintf(gDynstmt+strlen(gDynstmt), " and time < DATE_ADD(str_to_date('%s','%%Y%%m%%d'), INTERVAL 12 MONTH) ",edate);
      else if (ds2==6) sprintf(gDynstmt+strlen(gDynstmt), " and time < DATE_ADD(str_to_date('%s','%%Y%%m%%d'), INTERVAL 1 MONTH) ",edate);
      else if (ds2==8) sprintf(gDynstmt+strlen(gDynstmt), " and time < str_to_date('%s','%%Y%%m%%d')",edate);

      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,time  ");
      
      sprintf(gDynstmt+strlen(gDynstmt),") b on a.stid=b.stid and a.time=b.time and a.qc=b.qc  ");

      /* ±Æ§Ç */
      strcat(gDynstmt," order by 1,3,2 for update ");  
   }   
}

void fnPutDate(buf,date1,ds1)
  char *buf;
  int date1,ds1;
{  strcat(gDynstmt," and year");
   if (ds1==6) strcat(gDynstmt,"*100+month");
   if (ds1==8) strcat(gDynstmt,"*10000+month*100+day");
   sprintf(gDynstmt+strlen(gDynstmt),"%s%d",buf,date1);
}

void fnCompact(buf)
  char *buf;
{   int n;
    for(n=0; *(buf+n); n++)
       if (!strncmp(buf+n,"  ",2)) { *(buf+n)=0; n--; }
    n--;
    if (*(buf+n)==' ') *(buf+n)=0;
}

/* ÀË®Ö°õ¦æªºSQL«ü¥O¬O§_¿ù»~¡A­Y¬O«h¦L¥X¿ù»~½X */
void fnCheckError(msg)
  char *msg;
{}   //if (sqlca.sqlcode<0) fnErrUsage(msg); }


/* ¨Ì stid,flag ÅÜ¼Æ­È¬°±ø¥ó±qstdataªí®æ¨ú±o tab,freq,mdhn ¤T­ÓÅÜ¼Æ­È */
/*  ·s¼W¨ú±o½Õ©M¤ÀªRªí®æ tab */
void fnGetTabFreq()
{   //EXEC SQL select tab,freq,mdhn into :gTab,:gFreq,:gMdhn from mrbank.stdata where stid=:gStid and flag=:gFlag;
    sprintf(gstrSQL,"select tab,freq,mdhn from mrbank.stdata where stid='%s' and flag='%s';",gStid,gFlag);
    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_use_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);          
          if (row == NULL) {
             printf("mrbank.stdata¸ê®Æªí¤¤µL¦¹stid,flag±ø¥ó¤§¸ê®Æ! \n");             
             exit(1);
          }
          else {          
            strcpy(gTab,row[0]);
            gFreq=atoi( row[1] ? row[1] : "0");
            strcpy(gMdhn,row[2]);
          }
        }
        mysql_free_result(result);
    }


    //fnCheckError("not find tab,freq,mdhn for wrong (stid,flag)");
    fnCompact(gTab);
    sprintf(gstrSQL,"select tab  from mrbank.stdata where stid='%s' and flag='h';",gStid);
    if(gDebug==1)    printf("%s\n",gstrSQL);
    
    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_use_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);          
          if (row != NULL)
             strcpy(gTabh,row[0]);
        }
        mysql_free_result(result);
    }       

    fnCompact(gTabh);

}

void fnCheckSQL(char *strSQL) {
    int i;
    char str80[80];
    printf("--------------------------------------------------------------------------------\n");
    printf("%s\n",strSQL);
   // for(i=0;i<1+strlen(strSQL)/80;i++)   {
   //       strncpy(str80,strSQL+i*80,80);
   //       str80[80]='\0';
   //       printf("%s\n",str80);
   // }
    printf("--------------------------------------------------------------------------------\n");
}

/* ¦L¥XSQL¿ù»~½X */
void fnErrUsage(msg)
  char *msg;
{
    char stm[800];
    size_t sqlfc,stmlen=800;
    int i,j;
    //i=sqlgls(stm,&stmlen,&sqlfc);
    /* Trim spaces and tabs from beginning: */
    for (j=0;j<400;j++)  if(stm[j]=='\n') { i=j; stm[i]='\0'; break; }
    stm[stmlen]='\0';
    //printf("\n\nError Code= %d, %s\n",sqlca.sqlcode,msg);
    //printf("¿ù»~°T®§:%s\n",sqlca.sqlerrm.sqlerrmc);
    //printf("¿ù»~ªºSQL«ü¥O¥N½X¬°:%d,SQL¦r¦ê¦p¤U:\n",sqlfc);
    fnCheckSQL(stm);
    exit(1);
}

/* §PÂ_c ­È¬O§_¬°0~9ªºªü©Ô§B¼Æ¦r¦r¤¸*/
int fnIsDigit(c)
  char *c;
{  return ((*c>='0')&&(*c<='9')); }


/* ±N buf ¦r¦ê Âà¬°¾ã¼Æ­È¶Ç¦^ */
int fnGetNumber(buf)
  char *buf;
{   char *c;
    for(c=buf; *c; c++)
       if (!fnIsDigit(c)) {
          printf("%s isn't digital date",buf);
              fnErrUsage("date must be digital");
           }
    return atoi(buf);
}


/* ±N¤é´Á¦r¦êbuf ­ÈÂà¬°¾ã¼Æ­Èdate1¡A¤Î­pºâ¤é´Á¦ì¼Æ datesize ,¨Ã§PÂ_®æ¦¡¬O§_²Å¦X*/
void fnGetdate(buf,date1,datesize)
  char *buf;
  int *date1,*datesize;
{   int i,j;
    for(j=fnGetNumber(buf),i=0; buf[i]; i++);
    if (((i!=4)&&(i!=6)&&(i!=8))||(j<=0))
    {   printf("%s isn't (yyyy),(yyyymm),(yyyymmdd) format",buf);
           fnErrUsage("date must be (yyyy),(yyyymm),(yyyymmdd) format");
    }
    *date1=j;
    *datesize=i;
}

//void fnConnectORACLE(char *username,char *password) { //EXEC SQL CONNECT :username IDENTIFIED BY :password; }
void fnCommit() {} //EXEC SQL COMMIT; }
void fnSqlexit() {} //EXEC SQL COMMIT WORK RELEASE; }

/* ¥h°£ qcbuf ¤£¥²­nªº²Å¸¹°Æµ{¦¡ */
void fnTrim(char *s)
{
	/* Trim spaces and tabs from beginning: */
	int i=0,j;
	while((s[i]==' ')||(s[i]=='\t')||(s[i]=='\"')) { i++; }
	if(i>0) {
		for(j=0;j<strlen(s);j++) { s[j]=s[j+i];	}	
   	        s[j]='\0';
	}
	/* Trim spaces and tabs from end: */
	i=strlen(s)-1;
	while((s[i]==' ')||(s[i]=='\t')||(s[i]=='\"')) { i--; }
	if(i<(strlen(s)-1)) { s[i+1]='\0'; }
}

int fnFetchData_Tide()  {
//EXEC SQL FETCH cSpoolData INTO :gStid,:gQC,:gDateStr,:gTideWL:gTideWLi;}
  int i;
  MYSQL_ROW row = mysql_fetch_row(gResult);           
  if (row == NULL)      return FALSE;  
  else {  
      sprintf(gStid,row[0]);
      sprintf(gQC,row[1]);
      sprintf(gDateStr,row[2]);
      if (row[3]==NULL) {
        gTideWLi=-1;
        return FALSE;
      }
      else {
        gTideWLi=0;
        gTideWL=atoi(row[3] ? row[3] : "0" );            
        return TRUE;       
      }
  }    

}

int fnFetchData_Tide6() {
  //EXEC SQL FETCH cSpoolData INTO :gStid,:gQC,:gYYYY,:gMM,:gDD,:gHH,:gsTide6:gsTide6i;}
  int i;
  MYSQL_ROW row = mysql_fetch_row(gResult);           
  if (row == NULL) {
     return FALSE;
  }
  else {  
      sprintf(gStid,row[0]);
      sprintf(gQC,row[1]);
      gYYYY=atoi(row[2] ? row[2] : "0" );
      gMM=atoi(row[3] ? row[3] : "0" );      
      gDD=atoi(row[4] ? row[4] : "0" );      
      gHH=atoi(row[5] ? row[5] : "0" );            
      for (i=0;i<10;i++) {
         if (row[i+6] == NULL) {
           //*(&gsTide60.h0+i)=0;            
           *(&gsTide6i.i0+i)=-1; 
         }
         else
         {
           *(&gsTide6.m0+i)=atoi(row[i+6] ? row[i+6] : "0" ); 
           *(&gsTide6i.i0+i)=0; 
         }
      }
     return TRUE;       
  }    
  
}  


int fnFetchData_Tide60(){
  int i;
  
  //EXEC SQL FETCH cSpoolData INTO :gStid,:gQC,:gYYYY,:gMM,:gDD,:gsTide60:gsTide60i;
  MYSQL_ROW row = mysql_fetch_row(gResult);           
  if (row == NULL) {
     return FALSE;
  }
  else {  
      sprintf(gStid,row[0]);
      sprintf(gQC,row[1]);
      gYYYY=atoi(row[2] ? row[2] : "0" );
      gMM=atoi(row[3] ? row[3] : "0" );      
      gDD=atoi(row[4] ? row[4] : "0" );      
      for (i=0;i<24;i++) {
         if (row[i+5] == NULL) {
           //*(&gsTide60.h0+i)=0;            
           *(&gsTide60i.i0+i)=-1; 
         }
         else
         {
           *(&gsTide60.h0+i)=atoi(row[5+i] ? row[5+i] : "0" ); 
           *(&gsTide60i.i0+i)=0; 
         }
      }
      return TRUE;       
  }    
}

/*³vµ§¨ú±o¸ê®Æ¨Ã¶i¦æ¤é´Á¡B³sÄò©Ê¡B³Ì¤j³Ì¤p­­­ÈÀË®Ö */ 
void fnGetData() {
    int chkstep; 
    chkstep=0;    
    
    if(gDebug==1) printf("run fnGetData Starting..Tab=%s\n",gTab);
    if(gDebug==1) printf("run fnGetData SQL:%s\n",gDynstmt);

    /* ¶}±Ò¸ê®Æªí«ü¼Ð */
    if (mysql_query(gconn, gDynstmt)) warn_with_error(gconn);
    else {
      gResult = mysql_store_result(gconn);
      if (gResult == NULL) finish_with_error(gconn);      
      int num_rows = mysql_num_rows(gResult);
      // LockTable("mrbank.stdata","write");

  
      /* ­Y¸ê®Æªí¬°mrbank.tide6 ®É */
      if (strcmp(gTab,"mrbank.tide6") == 0 || strcmp(gTab,"mrbank.xtide6") == 0) {
        num_rows=num_rows*10; 
        if(gDebug==1) printf("run fnGetData for mrbank.tide6..\n");
          gDiff = (double*) malloc( sizeof(double)*num_rows);
          if ( gDiff==NULL ) { // °t¸m¥¢±Ñ®É­n¶i¦æªº³B¸m¡I }¡F
          printf("°O¾ÐÅé°t¸m¥¢±Ñ!\n");
          exit(1);
        }        

        /* ³vµ§¨ú±o¸ê®Æ¶}©l */
        gDiffnum=0;
        while(fnFetchData_Tide6()) {
          chkstep=0;
          fnTrim(gStid);
          if(gDebug==1) printf("gStid=%s,gYYYY=%d,gMM=%d,gDD=%d,gHH=%d\n",gStid,gYYYY,gMM,gDD,gHH);

          /* Diff»~®t¶qÀË®Ö */   
          if (chkstep==0 ) {  
             
             fnGetTide6PS() ;          /* ¨ú±o¸Ó®É¬q«e«á25¡B50¤p®É®É¨èªº¼é¦ì¸ê®Æ */
             chkstep=fnCheckDiffT6();  /* ­pºâ¬O§_¶W¹L»~®t¶q¡A­Y¶W¹L«h§ó·sQC='B' */
             if (gDebug==1) printf("³sÄò©Êdiff»~®t¶q­pºâ...Ok\n");                     
          }              
          /* ¶W¹L¼Ð·Ç®t2­¿ÀË®Ö QC='C' */
          if (chkstep==0 ) {
             
             chkstep= fnCheckRmseT6();
             if(gDebug==1) printf("¼Ð·Ç®t­È­pºâ...Ok\n");                               
             
          }            
        }                            
      }                  
    }
    /* ­Y¸ê®Æªí¬°mrbank.tide60 ®É */
    if (strcmp(gTab,"mrbank.tide60") == 0 || strcmp(gTab,"mrbank.xtide60") == 0 ) {

       /* ³vµ§¨ú±o¸ê®Æ¶}©l */
       // for(fnFetchData_Tide60(); /*!sqlca.sqlcode*/; fnFetchData_Tide60()) {
       while( fnFetchData_Tide60()){
          chkstep=0;
          fnTrim(gStid);
          if (gDebug==1) printf("gStid=%s,gQC=%s, gYYYY=%d,gMM=%d,gDD=%d\n",gStid,gQC,gYYYY,gMM,gDD);                     
          
          /* ¨ú±o¸Ó®É¬q«e«á25¡B50¤p®É®É¨èªº¼é¦ì¸ê®Æ */
          fnGetTide60PS() ;  
          chkstep=fnCheckDiffT60();  /* ­pºâ¬O§_¶W¹L»~®t¶q³Ì¤j­È¡A­Y¶W¹L«h§ó·sQC='B' */
          if (gDebug==1) printf("³sÄò©Êdiff»~®t¶q­pºâ...Ok\n");                     

          /* ¶W¹L¼Ð·Ç®t2­¿ÀË®Ö QC='C' */
          chkstep= fnCheckRmseT60();
          if(gDebug==1) printf("¼Ð·Ç®t­È­pºâ...Ok\n");                               
       }             
    }
    /* ­Y¸ê®Æªí¬°mrbank.tide ®É */
    else if (strcmp(gTab,"mrbank.tide") == 0 || strcmp(gTab,"mrbank.xtide") == 0) {
        /* ³vµ§¨ú±o¸ê®Æ */
        while( fnFetchData_Tide()) {
           chkstep=0;
           fnTrim(gStid);   
           if (gDebug==1) printf("gStid=%s,gQC=%s,gDateStr=%s,gTideWL=%d\n",gStid,gQC,gDateStr,gTideWL); 
     
           /* ¦¹´ú¯¸¦³³]©w»~®t¶q³Ì¤j­È®É¤~¶i¦æÀË®Ö */   
           fnGetTidePS() ;  /* ¨ú±o¸Ó®É¬q«e«á25¡B50¤p®É®É¨èªº¼é¦ì¸ê®Æ */
           chkstep=fnCheckDiffT();  /* ­pºâ¬O§_¶W¹L»~®t¶q³Ì¤j­È¡A­Y¶W¹L«h§ó·sQC='B' */
           if(gDebug==1) printf("¼Ð·Ç®t­È­pºâ...Ok\n");                               
        }

    }
    /* Ãö³¬«ü¼Ð³s½u */
}


/*** ¥Dµ{¦¡ ***************************************************/
int main(argc,argv)
  int argc;
  char *argv[];
{   
  int date1;
  int date2;
  int ds1;
  int ds2;
  long ltime;

  gDebug=0;

  /* argv[1]:´ú¯¸¥N½X(stid), argv[2]: ¸ê®ÆºX¼Ð(flag),argv[3]: °_©l®É¶¡(s), argv[4]: µ²§ô®É¶¡ */
  

  /* ³s±µ¸ê®Æ®w */
  fnConnectMYSQL("mr_tideqc","v8oijkybu7yauybqwo9nt7");
  
  if (argc < 5) {
     printf("Version 0.08_1011010\n½Ð¿é¤J ´ú¯¸¥N½X ¸ê®ÆºX¼Ð °_©l®É¶¡ µ²§ô®É¶¡°Ñ¼Æ!\n");
     fnSqlexit();        
     exit(1);
  } 

  if (argc >=6) 
    if ( strcmp(argv[5],"debug")==0 )   gDebug=1;
 

  /* ¨ú±o´ú¯¸¥N½X */
  strcpy(gStid,argv[1]);
  fnTrim(gStid);

  strcpy(gFlag,argv[2]); 
  /* strcpy(gFlag,"t"); */
  gFlag[1]=0;

  fnGetdate(argv[3],&date1,&ds1);   /* ¨ú±o°_©l¤é´Á */
  fnGetdate(argv[4],&date2,&ds2);   /* ¨ú±oµ²§ô¤é´Á */
 
  /* ¨Ì stid,flag ÅÜ¼Æ­È¬°±ø¥ó±qstdataªí®æ¨ú±o tab,freq,mdhn ¤T­ÓÅÜ¼Æ­È */
  if(gDebug==1) printf("step:1\n");
  fnGetTabFreq();   
  if(gDebug==1) printf("step:2\n");   

  /* ¨ú±o¸Ó´ú¯¸³Ì¤j¡B³Ì¤p­­­È¤Î³Ì¤j®t­È,¤Î¼Ð·Ç®t­È */
  gIdmax=-1;gIdmin=-1;gIdifmx=-1;gIsd=-1;    
  
  sprintf(gstrSQL,"select dmax,dmin,difmx,sd from mrbank.stitemqc where stid='%s' and flag='%s';",gStid,gFlag);
  if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);          
          if (row==NULL) {
            printf("mrbank.stitemqc¸ê®Æªí¤¤µL¦¹stid,flag±ø¥ó¤§¸ê®Æ\n");
            //exit(1);
          } else {
            gIdmax=  row[0] ? 0 : -1 ;
            gIdmin=  row[1] ? 0 : -1 ;
            gIdifmx= row[2] ? 0 : -1 ;
            gIsd=    row[3] ? 0 : -1 ;
            gDmax=atoi( row[0] ? row[0] : "0");
            gDmin=atoi( row[1] ? row[1] : "0");
            gDifmx=atoi( row[2] ? row[2] : "0");
            gSd=atoi( row[3] ? row[3] : "0");
            /* printf("%s,k=%d\n",gstrSQL,k ); */
          }  
        }
        mysql_free_result(result);
  }

  //if(gDebug==1) printf ("´ú¯¸%s:(%d:%hd,%d:%hd,%d:%hd,%d:%hd)\n",gStid,gDmax,gIdmax,gDmin,gIdmin,gDifmx,gIdifmx,gSd,gIsd);
  printf ("´ú¯¸%s«~ºÞ°Ñ¼Æ:(%d:%hd,%d:%hd,%d:%hd,%d:%hd)\n",gStid,gDmax,gIdmax,gDmin,gIdmin,gDifmx,gIdifmx,gSd,gIsd);  
       
  /* sql¬d¸ß«ü¥O³]©w*/
  if(gDebug==1) printf("step:3\n");   
  fnSetTcolumns(date1,date2,ds1,ds2);
  if(gDebug==1) printf("step:4\n");   
  if(gDebug==1) fnCheckSQL(gDynstmt);

  
  /* ¨ú±o¸ê®Æ */     
  fnGetData(); 
  
  fnStDev();
  gDifmx=(int) floor((gDiffAvg+8*gDiffST)/100)*100;
  printf("diff¥­§¡­È=%f,¼Ð·Ç®t=%f,diff+6Sigma=%f,gdixmx=%d,¶W¹L6Sigma­Ó¼Æ=%d\n",gDiffAvg,gDiffST,gDiffAvg+6*gDiffST,gDifmx,gDiffnum);
 
 
  gStitemqcnum=-1;
  sprintf(gstrSQL,"select dmax,dmin,difmx,sd from mrbank.stitemqc where stid=binary'%s' and flag=binary'%s';",gStid,gFlag);
  if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);       
        if (result == NULL) warn_with_error(gconn);
        printf(" mysql_num_rows=%d\n", mysql_num_rows(result));         
        if ( mysql_num_rows(result)==0) 
          gStitemqcnum=0;
        else if ( mysql_num_rows(result)==1)
          gStitemqcnum=1;                
        mysql_free_result(result);
  }
  
  if (gStitemqcnum==0) {  //·s¼W¤@µ§stitemqc  
   sprintf(gstrSQL,"insert into mrbank.stitemqc (stid,flag,cname,difmx ) values ('%s','%s','',%d);",gStid,gFlag,gDifmx); 
   printf("%s\n",gstrSQL);   
   if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       printf("ok:%s\n",gstrSQL);       
   }     
  } 
  //else if (gStitemqcnum==1){   //§ó·sstitemqc  
  // sprintf(gstrSQL,"update  mrbank.stitemqc  set difmx=%d  where stid=binary'%s' and flag=binary'%s';",gDifmx,gStid,gFlag); 
  // printf("%s\n",gstrSQL);   
  // if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
  //     printf("ok:%s\n",gstrSQL);       
  // }   
 //}  
   
  


  printf("­pºâµ²§ô...\n");       
  fnCommit(); 
  fnSqlexit();
  

  free(gDiff); // ÄÀ©ñ¤w°t¸mªº°O¾ÐÅé
}

/*** ¥Dµ{¦¡µ²§ô **********************************************************/

