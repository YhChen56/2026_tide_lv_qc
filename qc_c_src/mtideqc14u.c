/************************************************************************************
  編繹指令: 
  tideqc程式的資料處理原則
  1.程式所需參數為 測站代碼、起始時間、結束時間  stid, flag, sdate, edate
  2.處理的資料限定 QC值為 A-Z 的資料
  3.處理的表格資料限定為 (X)TIDE, (X)TIDE6, (X)TIDE60 

  qc='A' 超過最大最小限值
  qc='B' 連續性檢查
  qc='C' 超過兩倍標準差
  qc='D' 日期格式錯誤
        
  Ver:008  2012/11/18 新增tide6,tide60表格資料之標準差2倍qc標記為'C'功能
  Ver:009  2017/03/21 修改為MYSQL資料庫版本
  Ver:010  2017/03/28 修改輸入參數為 stid(+all) sdate edate
  Ver:010  2017/05/26 調整品管順序，將diff品管調整至最後檢查
  Ver:012  2018/06/13 關閉FLAG=B的連續性檢核功能
  Ver:013  2020/05/26 1.預計修改FLAG=B連續性檢核方式 
                      2.預計加一參數，只檢核顯示資料表不MARK
  Ver:014  2020/08/16 同Ver13,刪除不用副程式
  Ver:014  2020/09/06 輸入格式 [-c][-w] 測站代碼[+all][+offer] [起始時間] [結束時間]
*************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <my_global.h>
#include <my_sys.h>
#include <m_string.h>   /* for strdup() */
#include <mysql.h>
#include <my_getopt.h>
#include <time.h>


/* 全域變數宣告 */
char  gstrSQL[2000];   /* SQL指令字串變數 */
char  gDynstmt[2000];  /* SQL指令字串變數 */
char  gTab[21];        /* 資料表格名稱 */
char  gTabh[21];       /* 資料表格名稱 */
char  gFlag[2];        /* 資料旗標 */
char  gStid[7];        /* 測站代碼 */
char  gMdhn[2];        /* 最小時間格式 */
char  gQC[2];          /* 資料品質 */
int   gDate1;          /* 起始日期變數 */ 
int   gDate2;          /* 結束日期變數 */
int   gDs1;            /* 起始日期的位數 */
int   gDs2;            /* 結束日期的位數 */
int   gFreq;           /* 施測頻率 */
int   gChkDate;        /* 檢核日期格式的變數，其值為-1時，表日期格式有誤 */ 
int   gDateChkStatus;  /* sql_error 對 日期檢核的排除旗標 */
int   gDebug;          /* 設定執行狀況是否為debug模式，當值為1時，為debug模式，提供顯示一些debug資訊 */
int   gWQC;            /* 值為0時僅Check不寫入,值為1時Check&更改QC值 */
int   gALL;
int   gOFFER;
int   gYYYY,gMM,gDD,gHH,gMi,gSe; /*單一筆資料的年、月、日、時、分、秒變數 */

static int   gDmax,gDmin,gDifmx,gSd;     /* 測站的最大、最小限值及最大差值,標準差值 */   
short gIdmax,gIdmin,gIdifmx,gIsd; /* 測站的最大、最小限值及最大差值,標準差值資料變數的檢索 */
int   gSdmulti=3;      //標準差倍數設定
char  gDateStr[15];          /* Tide表格 時間字串 YYYYMMDDHHMISS */
int   gTideWL;               /* Tide表格 潮高 */
short gTideWLi;              /* Tide表格 潮高index */
int   gTide[4];              /* Tide +-25,50時表格 潮高 */
short gTidei[4];             /* Tide +-25,50時表格 潮高index */

MYSQL_RES *gResult;


/* 自訂結構定義 */
struct{ int m0,m1,m2,m3,m4,m5,m6,m7,m8,m9; }   gsTide6,gsTide6h,gsT6B1,gsT6F1;
struct{ short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9; } gsTide6i,gsTide6hi,gsT6B1i,gsT6F1i;

struct{ int h0,h1,h2,h3,h4,h5,h6,h7,h8,h9,h10,h11,h12,h13,h14,h15,h16,h17,h18,h19,h20,h21,h22,h23;} gsTide60,gsTide60h,gsT60B1,gsT60F1; 
struct{ short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9,i10,i11,i12,i13,i14,i15,i16,i17,i18,i19,i20,i21,i22,i23; } gsTide60i,gsTide60hi,gsT60B1i,gsT60F1i;

/* 函式宣告 */
void fnConnectMYSQL(char *username,char *password);
void fnCommit();
void fnSqlexit();
void fnTrim(char *s);
void fnVersion(); 

void fnPutDate(char *buf,int date1,int ds1);
void fnCompact(char *buf);
void fnCheckError(char *msg);
void fnGetTab();
void fnCheckSQL(char *);
void fnGetdate(char *buf, int *date1,int *datesize);
int  fnGetNumber(char *buf);
int  fnIsDigit(char *c);
void fnErrUsage(char *msg);
void fnSetTcolumns(); /* 設定取得資料的SQL指令 */

void fnGetData();           /* 取得資料主要副程式 */
void fnGetStitemQC();       /* 取得 stitemqc 品管變數值 */
void fnGetLastMonthDay();   /* 取得 前一個月的gDate1,gDs1,gDate2,gDs2*/


void fnGetTidePS();         /* 取得Tide表格前後25、50小時的潮位資料 */
void fnGetTide6PS();        /* 取得Tide6表格前後25、50小時的潮位資料 */
void fnGetTide60PS();       /* 取得Tide60表格前後25、50小時的潮位資料 */

void fnGetTideBF();         /* 取得Tide表格前後1小時的潮位資料 */
void fnGetTide6BF();        /* 取得Tide6表格前後1小時的潮位資料 */
void fnGetTide60BF();       /* 取得Tide60表格前後24小時的潮位資料 */

int  fnFetchData_Tide6();   /* 取得Tide6表格資料的FETCH指令 */
int  fnFetchData_Tide60();  /* 取得Tide60表格資料的FETCH指令 */
int  fnFetchData_Tide();    /* 取得Tide表格資料的FETCH指令 */ 

int fnCheckDateT6();        /* Tide6  表格資料的日期檢核 */
int fnCheckDateT60();       /* Tide60 表格資料的日期檢核 */ 

int fnCheckDiffT();         /* Tide   表格資料的連續性檢核 */  
int fnCheckDiffT6();        /* Tide6  表格資料的連續性檢核 */  
int fnCheckDiffT60();       /* Tide60 表格資料的連續性檢核 */  

int fnCheckDiffSDT();         /* Tide   表格資料的連續性檢核 */  
int fnCheckDiffSDT6();        /* Tide6  表格資料的連續性檢核 */  
int fnCheckDiffSDT60();       /* Tide60 表格資料的連續性檢核 */  

int fnCheckMaxMinT();       /* Tide   表格資料的最大最小限值檢核 */  
int fnCheckMaxMinT6();      /* Tide6  表格資料的最大最小限值檢核 */  
int fnCheckMaxMinT60();     /* Tide60 表格資料的最大最小限值檢核 */  

int fnCheckRmseT();         /* Tide   表格資料的RMSE 2倍檢核 */  
int fnCheckRmseT6();        /* Tide6  表格資料的RMSE 2倍檢核 */        
int fnCheckRmseT60();       /* Tide60 表格資料的RMSE 2倍檢核 */  

void exeOneStation();
void exeALLStation();

void PrintVersion();

void finish_with_error(MYSQL *con);
void warn_with_error(MYSQL *con);
int fnDateAdd( int yyyymmdd,int days);
long fnHourAdd( long yymmddhh,int hours);

static char *opt_host_name = "localhost";    /* server host (default=localhost) */
static char *opt_user_name = "";    /* username (default=login name) */
static char *opt_password = "";     /* password (default=none) */
static unsigned int opt_port_num = 0; /* port number (use built-in value) */
static char *opt_socket_name = NULL;  /* socket name (use built-in value) */
static char *opt_db_name = "mrbank";      /* database name (default=none) */
static unsigned int opt_flags = CLIENT_FOUND_ROWS ;    /* connection flags (none) */
static int ask_password = 0;          /* whether to solicit password */

static MYSQL *gconn;                   /* pointer to connection handler */

/* 取得 前一個月的gDate1,gDs1,gDate2,gDs2*/
void fnGetLastMonthDay(){
    struct tm time_check;
    time_t ttime;
    
    time(&ttime); //取得系統時間
    time_check = *localtime(&ttime); //轉為tm格式
    
    time_check.tm_mday = 0;  //日設為0，變成上月月底日期
    ttime=mktime(&time_check); //轉回time_t格式
    time_check = *localtime(&ttime); //轉為tm格式
    gDate2=(time_check.tm_year+1900)*10000+(time_check.tm_mon+1)*100+time_check.tm_mday;
    gDs2=8;
    gDate1=(time_check.tm_year+1900)*10000+(time_check.tm_mon+1)*100+1;
    gDs1=8;    
    
}

/*整數值日期YYYYMMDDHH 加減Hours*/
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

/*整數值日期YYYYMMDD加減*/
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
  
  opt_user_name=username;
  opt_password=password;
  if(gDebug==1) printf("init0...ok\n");    
  if (mysql_library_init (0, NULL, NULL))   {
     printf("mysql_library_init() failed\n");
     exit (1);
  }
  if(gDebug==1) printf("init1...ok\n");  
  /* initialize connection handler */
  gconn = mysql_init (NULL);
  if (gconn == NULL)        {
      printf ( "mysql_init() failed (probably out of memory)\n");
      exit (1);
  }
  if(gDebug==1) printf("init2...ok\n");  
  /* connect to server */
  if (mysql_real_connect (gconn, opt_host_name, opt_user_name, opt_password,
                          opt_db_name, opt_port_num, opt_socket_name, opt_flags) == NULL){
      printf ("mysql_real_connect() failed! \n");
      mysql_close (gconn);
      exit (1);
  }
  if(gDebug==1) printf("init3...ok\n");  
}


/* Tide6表格資料的日期檢核，若無誤則傳回0，若日期格式有誤則回傳 1 */
int fnCheckDateT6() {

    long chkdate,ymd;    
    struct tm time_check;
    time_t ttime;    

    /* 欲檢核日期 變數 gYYYY,gMM,gDD,gHH */    
    chkdate=gYYYY*1000000+gMM*10000+gDD*100+gHH;
    
    time_check.tm_year = gYYYY - 1900;
    time_check.tm_mon  = gMM - 1;
    time_check.tm_mday = gDD ;
    time_check.tm_hour = gHH;
    time_check.tm_min  = 0;
    time_check.tm_sec  = 1;
    time_check.tm_isdst = -1;

    ttime=mktime(&time_check);
    time_check = *localtime(&ttime);
    ymd=(long)(time_check.tm_year+1900)*1000000+(time_check.tm_mon+1)*10000+time_check.tm_mday*100+time_check.tm_hour;
    //printf("ymd=%d,yyyymmdd=%d\n",ymd,yyyymmdd);
    if (ymd != chkdate ) { gDateChkStatus=1; return 1; }
    else {gDateChkStatus=0; return 0;  }
    
}


/* 檢測Tide60表格資料的年、月、日，若無誤則傳回0，若日期格式有誤則回傳 1 */
int fnCheckDateT60() {

    long chkdate,ymd;    
    struct tm time_check;
    time_t ttime;    

    /* 欲檢核日期 變數 gYYYY,gMM,gDD*/    
    chkdate=gYYYY*10000+gMM*100+gDD;
    
    time_check.tm_year = gYYYY - 1900;
    time_check.tm_mon  = gMM - 1;
    time_check.tm_mday = gDD ;
    time_check.tm_hour = 0;
    time_check.tm_min  = 0;
    time_check.tm_sec  = 1;
    time_check.tm_isdst = -1;

    ttime=mktime(&time_check);
    time_check = *localtime(&ttime);
    ymd=(long)(time_check.tm_year+1900)*10000+(time_check.tm_mon+1)*100+time_check.tm_mday;
    // printf("ymd=%d,yyyymmdd=%d\n",ymd,chkdate);
    if (ymd != chkdate ) { gDateChkStatus=1; return 1; }
    else {gDateChkStatus=0; return 0;  }

}

/*=== Tide6表格資料單一資料列10筆資料的RMSE 2倍差檢核,若超出，則將資料旗標更新為QC='C' */ 
int fnCheckRmseT6() {
  int i;
  char strSQL[2000];  
  

     /* 產生取得天文潮的SQL指令 */
     if ( strcmp(gTabh,"noTabh")==0 ) {
        if(gDebug==1) printf("無天文潮資料，不進行RMSE 2倍差檢核\n");    
        return 0;
     }
     sprintf(gstrSQL,"select min0,min1,min2,min3,min4,min5,min6,min7,min8,min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s where stid='%s' and year=%d and month=%d and day=%d and hour=%d and qc='h' ",gTabh,gStid,gYYYY,gMM,gDD,gHH);

     /* 取得天文潮資料 */
     for (i=0;i<10;i++) *(&gsTide6hi.i0+i)=-1;     
     
     //if(gDebug==1) fnCheckSQL(gstrSQL);     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此stid,flag條件之天文潮資料\n",gTab);
          } else {
            for (i=0;i<10;i++) {
               *(&gsTide6hi.i0+i)= row[i] ? 0 : -1 ;
               *(&gsTide6h.m0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               
        
     /*比對gsTide6與gsTide6h是否超出RMSE的2倍值*/
     for (i=0;i<10;i++) {
       
        /* 實測及天文潮都有資料時才比對 */ 
        if (*(&gsTide6hi.i0+i)==0 && *(&gsTide6i.i0+i)==0 ) {
          if ( abs(*(&gsTide6h.m0+i) - *(&gsTide6.m0+i)) >= gSdmulti*gSd) {
             if(gDebug==1) {
               printf("stid=%s,date=%d/%d/%d %dgsTide6h.m%d=%d,gsTide6.m%d=%d ",gStid,gYYYY,gMM,gDD,gHH,i,*(&gsTide6h.m0+i),i,*(&gsTide6.m0+i));
               printf("實測-天文潮絕對值=%d \n",abs(*(&gsTide6h.m0+i) - *(&gsTide6.m0+i)) );
             }
             return 1; 
          }
          else {
             if (gDebug) printf("實測-天文潮絕對值=%d \n",abs(*(&gsTide6h.m0+i) - *(&gsTide6.m0+i)));
          } 
        }
     }

  return 0;
  
}

/* Tide60表格資料單一資料列24筆資料的RMSE 2倍差檢核,若超出，則將資料旗標更新為QC='C' */ 
int fnCheckRmseT60() {
  int i,iHH;
  char strSQL[2000];  
  
  /* 需取 gYYYY,gMM,gDD 0-23時資料24筆來比對 */
  /* 產生取得天文潮的SQL指令 同為 tide6ha */
  if ( strcmp(gTabh,"mrbank.tide60")==0 ) {         
     /* 產生取得天文潮的SQL指令 */
     sprintf(gstrSQL,"select hr0,hr1,hr2,hr3,hr4,hr5,hr6,hr7,hr8,hr9,hr10,hr11,hr12,hr13,hr14,hr15,hr16,hr17,hr18,hr19,hr20,hr21,hr22,hr23");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s where stid='%s' and year=%d and month=%d and day=%d and qc='h' ",gTabh,gStid,gYYYY,gMM,gDD);
     /* 取得天文潮資料 */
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
            if (gDebug==1) printf("%s資料表中無此stid,flag,year,month,day=(%s,h,%d,%d,%d)條件之資料\n",gTab,gYYYY,gMM,gDD);            
          } else {
            for (i=0;i<24;i++) {
               *(&gsTide60hi.i0+i)= row[i] ? 0 : -1 ;
               *(&gsTide60h.h0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }                    

     /*比對gsTide60與gsTide60h是否超出RMSE的2倍值*/
     for (i=0;i<24;i++) {
       
        /* 實測及天文潮都有資料時才比對 */ 
        if (*(&gsTide60hi.i0+i)==0 && *(&gsTide60i.i0+i)==0 ) {
          if ( abs(*(&gsTide60h.h0+i) - *(&gsTide60.h0+i)) >= gSdmulti*gSd) {
             if(gDebug==1) {
               printf("stid=%s,date=%d/%d/%d gsTide60h.h%d=%d,gsTide60.h%d=%d ",gStid,gYYYY,gMM,gDD,i,*(&gsTide60h.h0+i),i,*(&gsTide60.h0+i));
               printf("實測-天文潮絶對值=%d \n",abs(*(&gsTide60h.h0+i) - *(&gsTide60.h0+i)) );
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
        /* 取得天文潮資料 */
        for (i=0;i<10;i++) *(&gsTide6hi.i0+i)=-1;     
        if(gDebug==1) fnCheckSQL(gstrSQL);
        if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
          MYSQL_RES *result = mysql_store_result(gconn);
          if (result == NULL) warn_with_error(gconn); else {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row==NULL) {
            //if (gDebug==1) printf("%s資料表中無此stid,flag條件之資料\n",gTab);              
            if (gDebug==1) printf("%s資料表中無此stid,flag,year,month,day,hour=(%s,h,%d,%d,%d,%d)條件之資料\n",gTab,gYYYY,gMM,gDD);                        
            } else {
              for (i=0;i<24;i++) {
                 *(&gsTide6hi.i0+i)= row[i] ? 0 : -1 ;
                 *(&gsTide6h.m0+i)=atoi( row[i] ? row[i] : "0") ;
              }
            }
          }
          mysql_free_result(result);
        }                            
        
        
        /*比對gsTide60與gsTide6h是否超出RMSE的2倍值*/                
     
        /* 實測及天文潮都有資料時才比對 */ 
        if (*(&gsTide6hi.i0)==0 && *(&gsTide60i.i0+iHH)==0 ) {
           if ( abs(*(&gsTide6h.m0) - *(&gsTide60.h0+iHH)) >= gSdmulti*gSd) {
              if(gDebug==1) {
                printf("stid=%s,date=%d/%d/%d %dgsTide6h.m%d=%d,gsTide6.m%d=%d ",gStid,gYYYY,gMM,gDD,gHH,i,*(&gsTide6h.m0),i,*(&gsTide60.h0+iHH));
                printf("實測-天文潮絶對值=%d \n",abs(*(&gsTide6h.m0) - *(&gsTide60.h0+iHH)) );
              }
              return 1; 
           }
        }      
     } 
  }
   
  return 0;
  
}

/* Tide表格資料單一資料的RMSE 2倍差檢核,若超出，則將資料旗標更新為QC='C' */ 
int fnCheckRmseT() {
  int i;
  int   *pT6;
  short *pT6i;
  char strSQL[2000];  
  
  pT6= &gsTide6h.m0;     
  pT6i = &gsTide6hi.i0;

     /* 產生取得天文潮的SQL指令 */
     sprintf(gstrSQL,"select min0,min1,min2,min3,min4,min5,min6,min7,min8,min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and year=%d and month=%d and day=%d and hour=%d and qc='h' ",gTabh,gStid,gYYYY,gMM,gDD,gHH);

     /* 取得天文潮資料 */
     for (i=0;i<10;i++) *(&gsTide6hi.i0+i)=-1;     
    // EXEC SQL PREPARE statSh FROM :gstrSQL;
    // EXEC SQL DECLARE csh0 CURSOR FOR statSh;
    // EXEC SQL OPEN csh0;
    // EXEC SQL FETCH csh0 INTO :gsTide6h:gsTide6hi;
    // EXEC SQL CLOSE csh0;
     
     /*比對gsTide與gsTide6h是否超出RMSE的2倍值*/

  return 0;
  
}

/* Tide60表格單一資料列24筆資料的最大最小限值檢核,若超出，則將資料旗標更新為QC='A' */ 
int fnCheckMaxMinT60() {
  int i;
  int   *pT;
  short *pTi;
  char strSQL[2000];  
  
  pT= &gsTide60.h0;     
  pTi = &gsTide60i.i0;

  /*hr0..hr23 檢核是否超出最大、最小限值 */     

  /* 檢核是否超出最大限值,若超出，則將資料旗標更新為QC='A' */ 
  if (gIdmax != -1)
     for (i=0;i<24;i++) 
        if (pTi[i] != -1) 
           if ( pT[i] > gDmax ) {
              return 1;
           }

  /* 檢核是否超出最小限值,若超出，則將資料旗標更新為QC='A' */ 
  if (gIdmin != -1) 
     for (i=0;i<10;i++) 
        if (pTi[i] != -1) 
           if ( pT[i] < gDmin ) {
              return 1;
           }                    
  return 0;
}

/* Tide6表格資料單一資料列10筆資料的最大最小限值檢核,若超出，則將資料旗標更新為QC='A' */ 
int fnCheckMaxMinT6() {
  int i;
  int   *pT6;
  short *pT6i;
  char strSQL[2000];  
  
  pT6= &gsTide6.m0;     
  pT6i = &gsTide6i.i0;

  /*min0..min9 檢核是否超出最大、最小限值 */     

  /* 檢核是否超出最大限值 */ 
  if (gIdmax != -1) 
     for (i=0;i<10;i++) 
        if (pT6i[i] != -1)
           if ( pT6[i] > gDmax ) {
              return 1;
           }            

  /* 檢核是否超出最小限值 */ 
  if (gIdmin != -1) 
     for (i=0;i<10;i++) 
        if (pT6i[i] != -1) 
           if ( pT6[i] < gDmin ) {
              return 1;
           }            
  return 0;
  
}

/* Tide表格單筆資料的最大最小限值檢核,若超出，則將資料旗標更新為QC='A' */ 
int fnCheckMaxMinT() {
  char strSQL[2000];  

  /* 待檢核的潮位值變數 gTideWL:gTideWLi */   

  if(gDebug==1) printf("進行最大最小限值檢核!(WL=%d:%hd,Dmax=%d:%hd,Dmin=%d:%hd)\n",gTideWL,gTideWLi,gDmax,gIdmax,gDmin,gIdmin);

  /* 檢核是否超出最大限值 */ 
  if (gIdmax != -1 && gTideWLi != -1)     
     if ( gTideWL > gDmax ) return 1;
  
  /* 檢核是否超出最小限值 */ 
  if (gIdmin != -1 && gTideWLi != -1) 
     if ( gTideWL < gDmin ) return 1;

  return 0;   
}

/* New Tide表格單筆資料連續性檢查副程式,若超出，則將資料旗標更新為QC='B' */ 
int fnCheckDiffSDT() 
{  
  double diff1,diff2;
  int   pT,pTB1,pTF1;
  short pTi,pTB1i,pTF1i;

  /* pT 為檢測時間的潮位值變數,pTB1,pTF1 為-6,+6min時刻的潮位值變數 */
  pT    = gTideWL;     pTi= gTideWLi;
  pTB1 = gTide[0];   pTB1i= gTidei[0];
  pTF1 = gTide[1];   pTF1i= gTidei[1];

  /*單點 連續性差值計算及檢核 */
  diff1=0.0;
  diff2=0.0;
  
  /* 檢核點的資料需不為NULL時才需計算 */
  if ( pTi != -1 ) {
     if (( pTB1i == -1) && ( pTF1i != -1)){
          if (abs(pTF1-pT)> gDifmx) return 1;
        }
        else if (( pTB1i != -1) && (pTF1i != -1)){
          diff1=pT-pTB1;
          diff2=pTF1-pT;
          if (abs(diff1)>gSd && abs(diff2)>gSd && diff1*diff2 <0)   return 1;
        }
        else if (( pTB1i != -1) && (pTF1i == -1))
          if (abs(pT-pTB1)> gDifmx) return 1;


  }  /* end if */
  return 0;
}

/* New_Tide6表格單筆資料連續性檢核副程式 */
int fnCheckDiffSDT6()
{  
  int diff1,diff2;
  int i,Difmx,Sd;
  int   *pT6,*pT6B1,*pT6F1;
  short *pT6i,*pT6B1i,*pT6F1i;

  /* 當資料表為mrbank.tide6時  一列的最小時間單位為時 */
  /* m0時需比對前一小時最後一筆資料 */
  /* m9時需比對後一小時第一筆資料 */
  pT6    = &gsTide6.m0;     pT6i = &gsTide6i.i0;
  pT6B1 = &gsT6B1.m0;   pT6B1i= &gsT6B1i.i0;
  pT6F1 = &gsT6F1.m0;   pT6F1i= &gsT6F1i.i0;
  
  Difmx=1000;
  Sd=300;
    
  /*min0..min9 連續性差值計算及檢核 */     
  i=0;
  //printf("test!\n");
  if ( pT6i[0] != -1 ) {
        if (( pT6B1i[9] == -1) && (pT6i[1] != -1)){
          if (abs(pT6[1]-pT6[0])> Difmx) return 1;
        }
        else if (( pT6B1i[9] != -1) && (pT6i[1] != -1)){
          diff1=pT6[0]-pT6B1[9];
          diff2=pT6[1]-pT6[0];
          if (abs(diff1)>Sd && abs(diff2)>Sd && diff1*diff2 <0)   return 1; 
        }   
        else if (( pT6B1i[9] != -1) && (pT6i[1] == -1))
          if (abs(pT6[0]-pT6B1[9])> Difmx) return 1;  
  }  
  //i=1 to 8;
  for (i=1;i<9;i++) {  
     
     if ( pT6i[i] != -1 ) {
        if (( pT6i[i-1] == -1) && (pT6i[i+1] != -1)) { 
          if (abs(pT6[i+1]-pT6[i])> Difmx) return 1;
        }  
        else if (( pT6i[i-1] != -1) && (pT6i[i+1] != -1)){
          diff1=pT6[i]-pT6[i-1];
          diff2=pT6[i+1]-pT6[i];
          if (abs(diff1)>Sd && abs(diff2)>Sd && diff1*diff2 <0)   return 1; 
        }   
        else if (( pT6i[i-1] != -1) && (pT6i[i+1] == -1))
          if (abs(pT6[i]-pT6[i-1])> Difmx) return 1;
     }
  }  
  //i=9;
  if ( pT6i[9] != -1 ) {
        if (( pT6i[8] == -1) && (pT6F1i[0] != -1)){
           if (abs(pT6F1[0]-pT6[9])> Difmx) return 1;
        }   
        else if (( pT6i[8] != -1) && (pT6F1i[0] != -1)){
          diff1=pT6[9]-pT6[8];
          diff2=pT6F1[0]-pT6[9];
          if (abs(diff1)>Sd && abs(diff2)>Sd && diff1*diff2 <0)   return 1; 
        }   
        else if (( pT6i[8] != -1) && (pT6F1i[0] == -1))
          if (abs(pT6[9]-pT6[8])> Difmx) return 1;
  }  
  return 0;
}

/*T60 Tide60表格單筆資料連續性檢查副程式,若超出，則將資料旗標更新為QC='B' */ 
int fnCheckDiffSDT60()
{
  int diff1,diff2;
  int i;
  int   *pT,*pTB1,*pTF1;
  short *pTi,*pTB1i,*pTF1i;
  
  /* 當資料表為mrbank.tide60時  一列的最小時間單位為時 */
  /* 檢測點的潮位值變數，pT,pTB1,pTF1為當日、前後一日的潮位值變數 */
  pT    = &gsTide60.h0;     pTi= &gsTide60i.i0;
  pTB1  = &gsT60B1.h0;   pTB1i= &gsT60B1i.i0;
  pTF1  = &gsT60F1.h0;   pTF1i= &gsT60F1i.i0;
    
  /*hr0..hr23 誤差值計算及檢核 */     
  // i=0;
  if ( pTi[0] != -1 ) {
        if (( pTB1i[23] == -1) && (pTi[1] != -1)){
          if (abs(pT[1]-pT[0])> gDifmx) return 1;
        }
        else if (( pTB1i[23] != -1) && (pTi[1] != -1)){
          diff1=pT[0]-pTB1[23];
          diff2=pT[1]-pT[0];
          if (abs(diff1)>gSd && abs(diff2)>gSd && diff1*diff2 <0)   return 1; 
        }   
        else if (( pTB1i[23] != -1) && (pTi[1] == -1))
          if (abs(pT[0]-pTB1[23])> gDifmx) return 1;
  }  
  //i=1 to 22;
  for (i=1;i<23;i++) {  
     if ( pTi[i] != -1 ) {
        if (( pTi[i-1] == -1) && (pTi[i+1] != -1)){
          if (abs(pT[i+1]-pT[i])> gDifmx) return 1;
        }
        else if (( pTi[i-1] != -1) && (pTi[i+1] != -1)){
          diff1=pT[i]-pT[i-1];
          diff2=pT[i+1]-pT[i];
          if (abs(diff1)>gSd && abs(diff2)>gSd && diff1*diff2 <0)   return 1; 
        }   
        else if (( pTi[i-1] != -1) && (pTi[i+1] == -1))
          if (abs(pT[i]-pT[i-1])> gDifmx) return 1;
     }
  }  
  //i=23;
  if ( pTi[23] != -1 ) {
        if (( pTi[22] == -1) && (pTF1i[0] != -1)){
          if (abs(pTF1[0]-pT[23])> gDifmx) return 1;
        }
        else if (( pTi[22] != -1) && (pTF1i[0] != -1)){
          diff1=pT[23]-pT[22];
          diff2=pTF1[0]-pT[23];
          if (abs(diff1)>gSd && abs(diff2)>gSd && diff1*diff2 <0)   return 1; 
        }   
        else if (( pTi[22] != -1) && (pTF1i[0] == -1))
          if (abs(pT[23]-pT[22])> gDifmx) return 1;
  }  
  return 0;

}
  

/* ===取得Tide表格前後時間的潮位資料 */
void fnGetTideBF() {

     /* 依 gTab,gStid,gDateStr 取得前後6分鐘的資料 */
     /* 將 潮位值索引設為 -1 */
     gTidei[0]=-1; gTidei[1]=-1;

     if(gDebug==1) printf("取得Tide表格前後6分鐘的潮位資料\n");

     /* 產生取得 -6分鐘 的SQL指令 */
     sprintf(gstrSQL,"select wl from %s a where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL -6 MINUTE)and QC>='A' and QC <='Z' ",gTab,gStid,gDateStr);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL -6 MINUTE) and QC>='A' and QC <='Z' group by stid,time having stid=a.stid and time=a.time and max(qc)=a.qc ) ",gTab,gStid,gDateStr);

     //if(gDebug==1) fnCheckSQL(gstrSQL);
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此stid -6min條件之資料\n",gTab);
          } else {
            gTidei[0]= row[0] ? 0 : -1 ;
            gTide[0]=atoi( row[0] ? row[0] : "0") ;
          }
        }
        mysql_free_result(result);
     }

     /* 產生取得 +6分鐘 的SQL指令 */
     sprintf(gstrSQL,"select wl from %s a where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL 6 MINUTE)and QC>='A' and QC <='Z' ",gTab,gStid,gDateStr);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s where stid='%s' and time=date_add(str_to_date('%s','%%Y%%m%%d%%H%%i%%s'), INTERVAL 6 MINUTE) and QC>='A' and QC <='Z' group by stid,time having stid=a.stid and time=a.time and max(qc)=a.qc ) ",gTab,gStid,gDateStr);

     //if(gDebug==1) fnCheckSQL(gstrSQL);
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此stid +6min條件之資料\n",gTab);
          } else {
            gTidei[1]= row[0] ? 0 : -1 ;
            gTide[1]=atoi( row[0] ? row[0] : "0") ;
          }
        }
        mysql_free_result(result);
     }     



}

/*T60 取得Tide60表格前後1日的潮位資料 */
void fnGetTide60BF() {
    /* 依 gTab,gStid,gYY,gMM,gDD 參數 取得前後-1,1日的資料 */
     long yyyymmdd; 
     int yy,mm,dd,yymmdd;
     int i,j,k;
   
     /* 將指標值設為-1 */     
     for (i=0;i<24;i++) { *(&gsTide60i.i0+i)=-1; *(&gsTide60i.i0+i)=-1; }
      
     /* 取得 -1日的年月日:yy,mm,dd */
     //j=2;k=1;  

     yyyymmdd=gYYYY*10000+gMM*100+gDD; 
     /* printf("yyyymmdd=%ld,gYYYY=%d\n",yyyymmddhh,gYYYY); */
     yymmdd=fnDateAdd(yyyymmdd,-1);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* 產生取得 -1日 的SQL指令 */
     sprintf(gstrSQL,"select a.hr0,a.hr1,a.hr2,a.hr3,a.hr4,a.hr5,a.hr6,a.hr7,a.hr8,a.hr9,a.hr10,a.hr11,a.hr12,a.hr13,a.hr14,a.hr15,a.hr16,a.hr17,a.hr18,a.hr19,a.hr20,a.hr21,a.hr22 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s  where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and max(qc)=a.qc) ");
    
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此 -1日 條件之資料\n",gTab);            
          } else { 
            for (i=0;i<23;i++) {
               *(&gsT60B1i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT60B1.h0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          } 
        }
        mysql_free_result(result);
     }     
     
     /* 取得 +1日的年月日:yy,mm,dd */
     //j=3;k=1;  

     //EXEC SQL SELECT TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'YYYY'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'MM'), TO_CHAR(TO_DATE(:yyyymmdd,'YYYYMMDD')+:k,'DD') into :yy,:mm,:dd from dual;
     yymmdd=fnDateAdd(yyyymmdd,1);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* 產生取得 +1日 的SQL指令 */
     sprintf(gstrSQL,"select a.hr1,a.hr2,a.hr3,a.hr4,a.hr5,a.hr6,a.hr7,a.hr8,a.hr9,a.hr10,a.hr11,a.hr12,a.hr13,a.hr14,a.hr15,a.hr16,a.hr17,a.hr18,a.hr19,a.hr20,a.hr21,a.hr22,a.hr23 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s  where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and max(qc)=a.qc) ");
    
     //if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此 +1日 條件之資料\n",gTab);            
          } else { 
            for (i=0;i<23;i++) {
               *(&gsT60F1i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT60F1.h0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          } 
        }
        mysql_free_result(result);
     }          
}


/* 取得Tide6表格前後1小時的潮位資料 */
void fnGetTide6BF() {
    /* 依 gTab,gStid,gYY,gMM,gDD,gHH 參數 取得前後1小時的資料 */
     long yyyymmddhh,ymdh; 
     int yy,mm,dd,hh;
     int i;
     int m0,m1,m2,m3,m4,m5,m6,m7,m8,m9;
     short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9; 
   
     yyyymmddhh=gYYYY*1000000+gMM*10000+gDD*100+gHH; 
     ymdh=fnHourAdd(yyyymmddhh,-1);
     yy=ymdh/1000000;mm=(ymdh/10000) % 100; dd=(ymdh/100) % 100; hh=ymdh % 100;
     /* printf("yyyymmddhh=%ld,gYYYY=%d\n",yyyymmddhh,gYYYY); */
     
     /* 產生取得 -1hr時的SQL指令 */
     sprintf(gstrSQL,"select a.min0,a.min1,a.min2,a.min3,a.min4,a.min5,a.min6,a.min7,a.min8,a.min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day,hour having stid=a.stid and year=a.year and month=a.month and day=a.day and hour=a.hour and max(qc)=a.qc ) ");

     /* 將指標值設為-1 */     
     for (i=0;i<10;i++) *(&gsT6B1i.i0+i)=-1;     

     //if(gDebug==1) fnCheckSQL(gstrSQL);     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此 -1hr 條件之資料\n",gTab);            
            for (i=0;i<10;i++) {
               *(&gsT6B1i.i0+i)=  -1 ;
               *(&gsT6B1.m0+i)= 0 ;            
            }   
          } else {
            for (i=0;i<10;i++) {
               *(&gsT6B1i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT6B1.m0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               
     
     /* 產生取得 +1hr時的SQL指令 */     
     ymdh=fnHourAdd(yyyymmddhh,1);
     yy=ymdh/1000000;mm=(ymdh/10000) % 100; dd=(ymdh/100) % 100; hh=ymdh % 100;

     /* 產生取得 +1hr時的SQL指令 */     
     sprintf(gstrSQL,"select a.min0 ,a.min1 ,a.min2 ,a.min3 ,a.min4,a.min5,a.min6,a.min7,a.min8,a.min9 ");
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day,hour having stid=a.stid and year=a.year and month=a.month and day=a.day and hour=a.hour and max(qc)=a.qc ) ");


     /* 將指標值設為-1 */     
     for (i=0;i<10;i++) *(&gsT6F1i.i0+i)=-1; 
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此+1hr條件之資料\n",gTab);            
            for (i=0;i<10;i++) {
               *(&gsT6F1i.i0+i)= -1 ;
               *(&gsT6F1.m0+i)=0 ;               
            }            
          } else {
            for (i=0;i<10;i++) {
               *(&gsT6F1i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT6F1.m0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          }
        }
        mysql_free_result(result);
     }               
}

/* 潮位資料的SQL語法產生副程式 */
void fnSetTcolumns()

{   int i,j,m;
    char sdate[8],edate[8];

    /* 若資料表為mrbank.tide6 時 */ 
    if (strcmp(gTab,"mrbank.tide6") == 0 || strcmp(gTab,"mrbank.xtide6") == 0) {

      strcpy(gDynstmt,"select a.stid,a.qc,a.year,a.month,a.day,a.hour");
      for(j=10,i=0; i<j; sprintf(gDynstmt+strlen(gDynstmt),",a.min%d",i++));
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join ( select stid,max(qc) as qc,year,month,day,hour from %s where stid='%s' and qc>='A' and qc <='Z' ",gTab,gTab,gStid);

      /* 加入日期條件 */   
      if (gDate1==gDate2)
         fnPutDate("=",gDate1,gDs1);
      else {
         fnPutDate(">=",gDate1,gDs1);
         fnPutDate("<=",gDate2,gDs2);
      }
     
      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,year,month,day,hour) b on a.stid=b.stid and a.year=b.year and a.month=b.month and a.day=b.day and a.hour=b.hour and a.qc=b.qc ");

      /* 排序 */
      strcat(gDynstmt," order by 1,3,4,5,6 for update");   

     /* 若資料表為mrbank.tide60 時 */ 
    } else if (strcmp(gTab,"mrbank.tide60") == 0 || strcmp(gTab,"mrbank.xtide60") == 0 ) {
      strcpy(gDynstmt,"select a.stid,a.qc,a.year,a.month,a.day");
      for(i=0; i<24; sprintf(gDynstmt+strlen(gDynstmt),",a.hr%d",i++));
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join (select stid,max(qc) as qc,year,month,day from %s where stid='%s' and qc>='A' and qc <='Z' ",gTab,gTab,gStid);

      /* 加入日期條件 */   
      if (gDate1==gDate2)
         fnPutDate("=",gDate1,gDs1);
      else {
         fnPutDate(">=",gDate1,gDs1);
         fnPutDate("<=",gDate2,gDs2);
      }
      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,year,month,day ) b on a.stid=b.stid and a.year=b.year and a.month=b.month and a.day=b.day ");

      /* 排序 */
      strcat(gDynstmt," order by 1,3,4,5 for update ");   
            
    /* 若資料表為mrbank.tide 時 */ 
    } else if (strcmp(gTab,"mrbank.tide") == 0 || strcmp(gTab,"mrbank.xtide") == 0) {

      strcpy(gDynstmt,"select a.stid,a.qc,date_format(a.time,'%Y%m%d%H%i%S') as datestr,a.wl ");
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join (select stid,time,max(qc) as qc from %s where stid='%s' and qc>='A' and qc<='Z' ",gTab,gTab,gStid);

      /* 加入日期條件 */
      if      (gDs1==4) sprintf(sdate,"%4d0101",gDate1);
      else if (gDs1==6) sprintf(sdate,"%6d01",gDate1);
      else if (gDs1==8) sprintf(sdate,"%8d",gDate1);
      if      (gDs2==4) sprintf(edate,"%4d0101",gDate2);
      else if (gDs2==6) sprintf(edate,"%6d01",gDate2);
      else if (gDs2==8) sprintf(edate,"%8d",gDate2+1);      
      
      sprintf(gDynstmt+strlen(gDynstmt), " and time >= str_to_date('%s' ,'%%Y%%m%%d') ",sdate);      
      if      (gDs2==4) sprintf(gDynstmt+strlen(gDynstmt), " and time < DATE_ADD(str_to_date('%s','%%Y%%m%%d'), INTERVAL 12 MONTH) ",edate);
      else if (gDs2==6) sprintf(gDynstmt+strlen(gDynstmt), " and time < DATE_ADD(str_to_date('%s','%%Y%%m%%d'), INTERVAL 1 MONTH) ",edate);
      else if (gDs2==8) sprintf(gDynstmt+strlen(gDynstmt), " and time < str_to_date('%s','%%Y%%m%%d')",edate);

      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,time  ");
      
      sprintf(gDynstmt+strlen(gDynstmt),") b on a.stid=b.stid and a.time=b.time and a.qc=b.qc  ");

      /* 排序 */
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

/* 檢核執行的SQL指令是否錯誤，若是則印出錯誤碼 */
void fnCheckError(msg)
  char *msg;
{}   //if (sqlca.sqlcode<0) fnErrUsage(msg); }


/*** 依 stid,flag 變數值為條件從stdata表格取得 tab,freq,mdhn 三個變數值 */
/*  新增取得調和分析表格 tab */
void fnGetTab()
{   //EXEC SQL select tab,freq,mdhn into :gTab from mrbank.stdata where stid=:gStid and flag=:gFlag;
    sprintf(gstrSQL,"select tab from mrbank.stdata where stid='%s' and flag='%s';",gStid,gFlag);
    if(gDebug==1)    printf("%s\n",gstrSQL);
    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);          
          if (row == NULL) {
             printf("mrbank.stdata資料表中無此stid,flag條件之資料! \n");             
             mysql_free_result(result);             
             return;
          }
          else {          
            strcpy(gTab,row[0]);
          }
        }
        mysql_free_result(result);
    }
    if(gDebug==1)    printf("tab=%s\n",gTab);

    //fnCheckError("not find tab,freq,mdhn for wrong (stid,flag)");
    fnCompact(gTab);
    sprintf(gstrSQL,"select tab  from mrbank.stdata where stid='%s' and flag='h';",gStid);
    if(gDebug==1)    printf("%s\n",gstrSQL);
    
    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);          
          if (row != NULL)
             strcpy(gTabh,row[0]);
          else
             strcpy(gTabh,"noTabh");
             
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

/* 印出SQL錯誤碼 */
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
    //printf("錯誤訊息:%s\n",sqlca.sqlerrm.sqlerrmc);
    //printf("錯誤的SQL指令代碼為:%d,SQL字串如下:\n",sqlfc);
    fnCheckSQL(stm);
    exit(1);
}

/* 判斷c 值是否為0~9的阿拉伯數字字元*/
int fnIsDigit(c)
  char *c;
{  return ((*c>='0')&&(*c<='9')); }


/* 將 buf 字串 轉為整數值傳回 */
int fnGetNumber(buf)
  char *buf;
{   char *c;
    for(c=buf; *c; c++)
       if (!fnIsDigit(c)) {
           printf("%s isn't digital date",buf);
           PrintVersion();
           fnErrUsage("date must be digital");
       }
    return atoi(buf);
}

/* 將日期字串buf 值轉為整數值date1，及計算日期位數 datesize ,並判斷格式是否符合*/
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

/* 去除 qcbuf 不必要的符號副程式 */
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

/* 取得 stitemqc 品管變數值 */
void fnGetStitemQC() {
  /* 取得該測站最大、最小限值及最大差值,及標準差值 */
  gIdmax=-1;gIdmin=-1;gIdifmx=-1;gIsd=-1;    
//  EXEC SQL select dmax,dmin,difmx,sd into :gDmax:gIdmax,:gDmin:gIdmin,:gDifmx:gIdifmx,:gSd:gIsd from mrbank.stitemqc where stid=:gStid and flag=:gFlag;
  sprintf(gstrSQL,"select dmax,dmin,difmx,sd from mrbank.stitemqc where stid='%s' and flag=binary'%s';",gStid,gFlag);
  //printf("%s",gstrSQL);
   if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);          
          if (row==NULL) {
            printf("mrbank.stitemqc資料表中無此stid=%s,flag=%s條件之資料\n",gStid,gFlag);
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
            // gIdifmx=-1; //強迫取消B檢核設定
          }  
        }
        mysql_free_result(result);
  }


  if(gDebug==1) printf ("測站%s:(%d:%hd,%d:%hd,%d:%hd,%d:%hd)\n",gStid,gDmax,gIdmax,gDmin,gIdmin,gDifmx,gIdifmx,gSd,gIsd);
  //printf ("測站%s品管參數:(%d:%hd,%d:%hd,%d:%hd,%d:%hd)\n",gStid,gDmax,gIdmax,gDmin,gIdmin,gDifmx,gIdifmx,gSd,gIsd);  

}

/*逐筆取得資料並進行日期、連續性、最大最小限值檢核 */ 
void fnGetData() {
    int chkstep; 
    chkstep=0;    
    
    if(gDebug==1) printf("run fnGetData Starting..Tab=%s\n",gTab);
    if(gDebug==1) printf("run fnGetData SQL:\n%s\n",gDynstmt);

    /* 開啟資料表指標 */
    if (mysql_query(gconn, gDynstmt)) warn_with_error(gconn);
    else {
      gResult = mysql_store_result(gconn);
      if (gResult == NULL) finish_with_error(gconn);      
      int num_fields = mysql_num_fields(gResult);
      // LockTable("mrbank.stdata","write");
  
      /* 若資料表為mrbank.tide6 時 */
      if (strcmp(gTab,"mrbank.tide6") == 0 || strcmp(gTab,"mrbank.xtide6") == 0) {
        if(gDebug==1) printf("run fnGetData for mrbank.tide6..\n");

        /* 逐筆取得資料開始 */
        while(fnFetchData_Tide6()) {
          chkstep=0;
          fnTrim(gStid);
          if(gDebug==1) printf("gStid=%s,gYYYY=%d,gMM=%d,gDD=%d,gHH=%d\n",gStid,gYYYY,gMM,gDD,gHH);

          /* 日期格式檢核 */ 
          // if(gDebug==1) printf("日期格式檢核...\n");           
          chkstep=fnCheckDateT6();
          if (chkstep==1) {             
             sprintf(gstrSQL,"update %s set QC='D' where stid='%s' and year=%d and month=%d and day=%d and hour=%d and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gHH,gQC);                                    
             if ( gWQC==1 ) { if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); }   
             printf("tab=%s,stid=%s,%d/%d/%d:%d=>QC='D'日期格式有誤\n",gTab,gStid,gYYYY,gMM,gDD,gHH);                    
          }
          else if(gDebug==1) printf("日期格式檢核...Ok\n");           
          
          /* 最大最小限值檢核, 需通過日期檢核時才進行。 */     
          if (chkstep==0 ) {             
             chkstep= fnCheckMaxMinT6();
             if(chkstep==1) {
               sprintf(gstrSQL,"update %s set QC='A' where stid='%s' and year=%d and month=%d and day=%d and hour=%d and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gHH,gQC);                                    
               if ( gWQC==1 ) {  if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn);                       
               }   
               printf("tab=%s,stid=%s,%d/%d/%d:%d=>QC='A'超過最大最小限值\n",gTab,gStid,gYYYY,gMM,gDD,gHH);                    
             }
             else if(gDebug==1) printf("最大、最小限值檢核...Ok\n");                               
          }          

          /* 連續性檢核,需日期檢核ok且此測站有設定誤差量最大值時才進行檢核 */   
          if (chkstep==0 && gIdifmx != -1 ) {  
             
             fnGetTide6BF();          // 取得該時段前後6 min 時刻的潮位資料 
             chkstep=fnCheckDiffSDT6();  // 計算是否超過誤差量，若超過則更新QC='B'
             
             if (chkstep==1) {
               sprintf(gstrSQL,"update %s set QC='B' where stid='%s' and year=%d and month=%d and day=%d and hour=%d and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gHH,gQC);                                    
               if ( gWQC==1 ){                              
                  if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); }                      
               printf("tab=%s,stid=%s,%d/%d/%d:%d=>QC='B'超過連續性檢核誤差量\n",gTab,gStid,gYYYY,gMM,gDD,gHH);                    
             }
             else if(gDebug==1) printf("連續性誤差量檢核...Ok\n");                     
          } 
          /* 超過標準差n倍檢核 QC='C' */
          if (chkstep==0 && gIsd != -1 ) {
                                    
             if ( strcmp(gTabh,"noTabh")==0 ) {
                if(gDebug==1) printf("無天文潮資料，不進行RMSE 2倍差檢核\n");
             }    
             else {             
               chkstep= fnCheckRmseT6();
               if(chkstep==1) {
                 sprintf(gstrSQL,"update %s set QC='C' where stid='%s' and year=%d and month=%d and day=%d and hour=%d and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gHH,gQC);                                    
                 if ( gWQC==1 ) { if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); }                      
                 printf("tab=%s,stid=%s,%d/%d/%d:%d=>QC='C'超過標準差%d倍\n",gTab,gStid,gYYYY,gMM,gDD,gHH,gSdmulti);                    
               }
               else if(gDebug==1) printf("標準差%d倍值檢核...Ok\n",gSdmulti);                               
             }              
          }                      
        }                            
      }                  
    }
    /* 若資料表為mrbank.tide60 時 */
    if (strcmp(gTab,"mrbank.tide60") == 0 || strcmp(gTab,"mrbank.xtide60") == 0 ) {

       /* 逐筆取得資料開始 */
       // for(fnFetchData_Tide60(); /*!sqlca.sqlcode*/; fnFetchData_Tide60()) {
       while( fnFetchData_Tide60()){
          chkstep=0;
          fnTrim(gStid);
          if (gDebug==1) printf("gStid=%s,gQC=%s, gYYYY=%d,gMM=%d,gDD=%d\n",gStid,gQC,gYYYY,gMM,gDD);                     

          /* 日期格式檢核 */ 
          chkstep=fnCheckDateT60(); 
          if (chkstep==1) {
             if (strcmp(gTab,"mrbank.tide60") == 0)           
                {
                  sprintf(gstrSQL,"update mrbank.tide60 set QC='D' where stid='%s' and year=%d and month=%d and day=%d and QC='%s'",gStid,gYYYY,gMM,gDD,gQC);                                    
                }                 
             else if (strcmp(gTab,"mrbank.xtide60") == 0)
                {
                  sprintf(gstrSQL,"update mrbank.xtide60 set QC='D' where stid='%s' and year=%d and month=%d and day=%d and QC='%s'",gStid,gYYYY,gMM,gDD,gQC);                  
                }
             if ( gWQC==1 )                                
                if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); 
             //if(gDebug==1) 
             printf("stid=%s,%d/%d/%d=>QC='D'\n",gStid,gYYYY,gMM,gDD);
          }
          else if(gDebug==1) printf("日期格式檢核...Ok\n");                     

          /* 若通過誤差量檢核，則進行最大、最小限值檢核 */     
          if (chkstep==0 ) {
              if(fnCheckMaxMinT60()==1) {
                 sprintf(gstrSQL,"update %s set QC='A' where stid='%s' and year=%d and month=%d and day=%d and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gQC);                                                                                
                 if ( gWQC==1 )                                 
                    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn);                                                
                 //if(gDebug==1) 
                 //printf("stid=%s,%d/%d/%d=>QC='A'\n",gStid,gYYYY,gMM,gDD);                   
                 printf("tab=%s,stid=%s,%d/%d/%d:%d=>QC='A'超過最大最小限值\n",gTab,gStid,gYYYY,gMM,gDD,gHH);                                     
              }
              else if(gDebug==1) printf("最大、最小限值檢核...Ok\n");                               
           }
           
           /* 超過標準差2倍檢核 QC='C' */
           if (chkstep==0 && gIsd != -1) {
               chkstep= fnCheckRmseT60();
               if(chkstep==1) {
                  sprintf(gstrSQL,"update %s set QC='C' where stid='%s' and year=%d and month=%d and day=%d  and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gQC);
                 if ( gWQC==1 )                                  
                    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn);                                                                      
                  //if(gDebug==1) 
                  //printf("stid=%s,%d/%d/%d=>QC='C'\n",gStid,gYYYY,gMM,gDD);
                  printf("tab=%s,stid=%s,%d/%d/%d:%d=>QC='C'超過標準差%d倍\n",gTab,gStid,gYYYY,gMM,gDD,gHH,gSdmulti);                                      
               }
               else if(gDebug==1) printf("標準差%d倍值檢核...Ok\n",gSdmulti);                               
           }   
           
           /* 此測站有設定誤差量最大值時才進行檢核 */   
           if (chkstep==0 && gIdifmx != -1 ) {  
             //fnGetTide60PS() ;  /* 取得該時段前後25、50小時時刻的潮位資料 */
             //chkstep=fnCheckDiffT60();  /* 計算是否超過誤差量最大值，若超過則更新QC='B' */
             fnGetTide60BF(); /* 取得該時段前後1小時時刻的潮位資料 */
             chkstep=fnCheckDiffSDT60();  /* 計算是否超過差值限值，若超過則更新QC='B' */
             
             
             if (chkstep==1) {
                 //EXEC SQL UPDATE mrbank.tide60 set QC='B' WHERE CURRENT OF  cSpoolData;     
                 //EXEC SQL UPDATE mrbank.xtide60 set QC='B' WHERE CURRENT OF  cSpoolData;                                    
                 sprintf(gstrSQL,"update %s set QC='B' where stid='%s' and year=%d and month=%d and day=%d and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gQC);                                                          
                 if(gDebug==1) fnCheckSQL(gstrSQL);
                 if ( gWQC==1 )                
                    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn);         
                 //if(gDebug==1) 
                 //printf("stid=%s,%d/%d/%d=>QC='B'\n",gStid,gYYYY,gMM,gDD);                 
                 printf("tab=%s,stid=%s,%d/%d/%d=>QC='B'超過連續性檢核誤差量\n",gTab,gStid,gYYYY,gMM,gDD);                                     
             }                
                else if(gDebug==1) printf("連續性誤差量檢核...Ok\n");                                     
           }                                     
       }             
    }
    /* 若資料表為mrbank.tide 時 */
    else if (strcmp(gTab,"mrbank.tide") == 0 || strcmp(gTab,"mrbank.xtide") == 0) {
        /* 逐筆取得資料 */
        while( fnFetchData_Tide()) {
           chkstep=0;
           fnTrim(gStid);   
           if (gDebug==1) printf("gStid=%s,gQC=%s,gDateStr=%s,gTideWL=%d\n",gStid,gQC,gDateStr,gTideWL); 
     
           /* Tide表格無需日期格式檢核 */   
           
           /* 若通過誤差量檢核，則進行最大、最小限值檢核 */     
           if (chkstep==0 ) { 
              if(fnCheckMaxMinT()==1) {
                 //EXEC SQL UPDATE mrbank.tide set QC='A' WHERE CURRENT OF  cSpoolData;     
                 //EXEC SQL UPDATE mrbank.xtide set QC='A' WHERE CURRENT OF  cSpoolData;                                    
                 sprintf(gstrSQL,"update %s set QC='A' where stid='%s' and time=str_to_date('%s','%%Y%%m%%d%%H%%i%%s') and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gHH,gQC);                                                                                
                 if ( gWQC==1 )                                 
                    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn);                                                                      
                 //if(gDebug==1) printf("=>QC='A'\n"); 
                 printf("stid=%s,%s =>QC='A'\n",gStid,gDateStr);                
              }
              else if(gDebug==1) printf("最大、最小限值檢核...Ok\n");                               
           }
           
           /* 此測站有設定誤差量最大值時才進行檢核 */   
           if (chkstep==0 && gIdifmx != -1 ) {  
              fnGetTideBF() ;  /* 取得該時段前後資料的潮位資料 */
              chkstep=fnCheckDiffSDT();  /* 計算是否超過誤差量最大值，若超過則更新QC='B' */
              if (chkstep==1) {
                   sprintf(gstrSQL,"update %s set QC='B' where stid='%s' and time=str_to_date('%s','%%Y%%m%%d%%H%%i%%s') and QC='%s'",gTab,gStid,gDateStr,gQC);                                                                                
                   if ( gWQC==1 )                
                      if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn);                                                                      
                   //if(gDebug==1) 
                   printf("stid=%s,%s =>QC='C'\n",gStid,gDateStr);
                   //printf("=>QC='B'\n"); 
              }
              else if(gDebug==1) printf("連續性誤差量檢核...Ok\n");                                     
           }
           else if (gDebug==1) printf("此測站無設定最大差值!\n");                                      
        }
    }
    /* 關閉指標連線 */
}

void PrintVersion() {
        printf("\nVersion 0.14_20200906\n輸入格式 [-c][-w] 測站代碼[+all][+offer] [起始時間] [結束時間]  \n");
        printf("僅輸入 [-c] [-w]  測站代碼[+all][+offer] 執行系統時間前一個月資料品管 \n");
        printf("-c : 僅Check 不寫入\n");
        printf("-w : 品管結果寫入QC\n"); 
        printf("\n");        
        exit(1);
}

void CheckParam(int largc,char *largv[]) {
    
    int i;
    int llargc;
    
    gDebug=0;
    gWQC=0;
    if (strcmp(largv[largc-1],"-debug")==0){
       llargc=largc-1;
       gDebug=1;
    }    
    else llargc=largc;

    switch (llargc) {
     case 1: //無參數時

        PrintVersion();     
        break;              
     case 2: //輸入1個參數時 [+all][+offer][stid]
        if (strchr(largv[1],'-')>0) PrintVersion();  
        if (strcmp(largv[1],"+all")==0)   gALL=1;          
        else if (strcmp(largv[1],"+offer")==0) gOFFER=1; 
        strcpy(gStid,largv[1]);    
        fnTrim(gStid);
        gWQC=0;
        
        /* 取得上月起始、結束日期 */
        fnGetLastMonthDay();            
        break;                  
     case 3: //輸入2個參數時 [-c][-w] [+all][+offer][stid]
        if (strcmp(largv[1],"-c")==0)      gWQC=0;
        else if (strcmp(largv[1],"-w")==0) gWQC=1;     
        else PrintVersion();     
        
        if (strcmp(largv[2],"+all")==0)   gALL=1;          
        else if (strcmp(largv[2],"+offer")==0) gOFFER=1; 
        strcpy(gStid,largv[2]);    
        fnTrim(gStid);

        /* 取得上月起始、結束日期 */
        fnGetLastMonthDay();                         
        break;           
     case 4: //輸入3個參數時 [+all][+offer][stid] [startdate]  [enddate]
        if (strcmp(largv[1],"+all")==0)   gALL=1;          
        else if (strcmp(largv[1],"+offer")==0) gOFFER=1; 
        else if (strcmp(largv[1],"-c")==0)  PrintVersion();     
        else if (strcmp(largv[1],"-w")==0)  PrintVersion();     
        strcpy(gStid,largv[1]);    
        fnTrim(gStid);
        gWQC=0;
        fnGetdate(largv[2],&gDate1,&gDs1);   /* 取得起始日期 */
        fnGetdate(largv[3],&gDate2,&gDs2);   /* 取得結束日期 */    
        break;
     default:                  
     //case 5: //輸入4個參數時 [-c][-w] [+all][+offer][stid] [startdate]  [enddate]
        if (llargc>=5) {
          if (strcmp(largv[1],"-c")==0)   gWQC=0;
          else if (strcmp(largv[1],"-w")==0)   gWQC=1;     
          else PrintVersion();               
          
          if (strcmp(largv[2],"+all")==0)   gALL=1;          
          else if (strcmp(largv[2],"+offer")==0) gOFFER=1; 
          strcpy(gStid,largv[2]);                   
          fnTrim(gStid);

          fnGetdate(largv[3],&gDate1,&gDs1);   /* 取得起始日期 */
          fnGetdate(largv[4],&gDate2,&gDs2);   /* 取得結束日期 */    
        }  
        break;           
    }
//    if (gDebug) {
      printf("gDebug=%d\n",gDebug);
      printf("gWQC=%d\n",gWQC);
      printf("gStid=%s\n",gStid);
      printf("gALL=%d,gOFFER=%d\n",gALL,gOFFER);
      printf("gDate1=%d,gDdate2=%d\n",gDate1,gDate2);
//    }  

}


// 執行+ALL測站檢核 
void exeALLStation() {
     
     int num_rows,i,Date1,Date2;
     char **stidlist;
 
     strcpy(gTab,"mrbank.tide6");

     //取得測站列表
     //sprintf(gstrSQL,"select distinct stid from stdata where flag='t' and (tab='mrbank.tide6' or tab='mrbank.tide60') ");
     //2020.09.03 設定僅檢測tide6
     sprintf(gstrSQL,"select distinct stid from stdata where flag='t' and tab='mrbank.tide6' ");
     if (gOFFER) sprintf(gstrSQL+strlen(gstrSQL)," and offer='Y' ");
     
     /* 加入日期條件 */
     if (gDs1==4) Date1=gDate1*10000;
     else if (gDs1==6) Date1=gDate1*100;
     else Date1=gDate1;
     if (gDs2==4) Date2=gDate2*10000+9999;
     else if (gDs2==6) Date2=gDate2*100+99;     
     else Date2=gDate2;
     sprintf(gstrSQL+strlen(gstrSQL)," and DATEBEG <= %d and DATEEND >= %d",Date2,Date1);     
                   
     
     if(gDebug==1)    printf("%s\n",gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) finish_with_error(gconn); 
     MYSQL_RES *result = mysql_store_result(gconn);
     if (result == NULL) finish_with_error(gconn);
     num_rows = mysql_num_rows(result);
      
     stidlist = malloc(num_rows*sizeof(void *));
     for(i=0;i<num_rows;i++){
        *(stidlist+i) = malloc(7);
        MYSQL_ROW row = mysql_fetch_row(result);                  
        if (row != NULL) strcpy(stidlist[i],row[0]);        
     }       
     mysql_free_result(result);
      
     for(i=0;i<num_rows;i++){
      
        //逐一執行   
        strcpy(gStid,stidlist[i]);        
        printf("檢核測站stid=%s(%d/%d)...\n",gStid,i+1,num_rows);
        exeOneStation();
     }        
}

// 執行單一測站檢核 
void exeOneStation() {

     /* 依 stid,flag 變數值為條件從stdata表格取得 gTab 變數值 */
     fnGetTab();   
    
     /* 取得單站品管參數 */
     fnGetStitemQC();
    
     /* 產生sql查詢指令設定*/
     fnSetTcolumns();
  
     /* 取得資料&及資料檢核 */     
     fnGetData();     
}

/*** 主程式 ***************************************************/
int main(argc,argv)
  int argc;
  char *argv[];
{   
  long ltime;
  gDebug=0;
  gWQC=0;
  int num_rows,i;
  char **stidlist;
  struct tm *now;

            
  /* 取得輸入參數 */
  CheckParam(argc,argv);      
  
  /* 連接資料庫 */
  fnConnectMYSQL("mr_tideqc","v8oijkybu7yauybqwo9nt7");      
  strcpy(gFlag,"t");
  gFlag[1]=0;
  
 
  /*...*/
  /* 輸入stid 情形 */
  if ((gALL+gOFFER)==0){
    printf("\n執行單一測站檢核 Stid=%s\n",gStid);
    exeOneStation();
  }  
  else if (gALL==1) {  
    printf("\n執行所有測站檢核+all\n");
    exeALLStation();
  }  
  else if (gOFFER==1){
    printf("\n執行OFFER測站檢核+offer\n");  
    exeALLStation();
  }  
    
  time((time_t *)&i);
  now=localtime((time_t *)&i);
  now->tm_year+=1900;
  printf("\n%d/%2.2d/%2.2d %2.2d:%2.2d"  ,  now->tm_year  ,  ++now->tm_mon  ,now->tm_mday,  now->tm_hour  ,  now->tm_min );
  printf(" 檢核結束...");       

  if (gWQC) printf("*品管結果寫入QC*\n\n");
  else printf("*品管結果無寫入QC*\n\n");
  
  fnCommit(); 
  fnSqlexit();
}

/*** 主程式結束 **********************************************************/

