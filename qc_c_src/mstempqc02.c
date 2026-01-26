/************************************************************************************
  海溫自動品管程式
  編繹指令: 
  mstempqc 程式的資料處理原則
  1.程式所需參數為 測站代碼、起始時間、結束時間  stid, flag, sdate, edate
  2.處理的資料限定 QC值為 A-Z 的資料
  3.處理的表格資料限定為 STEMP1,STEMP6
  

  qc='A' 超過最大最小限值
  qc='B' 連續性檢查
  qc='D' 日期格式錯誤
        
  Ver:002  2022/04/24 +all,+offer 僅處理STEMP6資料表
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

MYSQL_RES *gResult;


/* 自訂結構定義 */
struct{ int m0,m1,m2,m3,m4,m5,m6,m7,m8,m9; }   gsTemp6,gsTemp6h,gsT6B1,gsT6F1;
struct{ short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9; } gsTemp6i,gsTemp6hi,gsT6B1i,gsT6F1i;

struct{ int h0,h1,h2,h3,h4,h5,h6,h7,h8,h9,h10,h11,h12,h13,h14,h15,h16,h17,h18,h19,h20,h21,h22,h23;} gsTemp60,gsTemp60h,gsT60B1,gsT60F1; 
struct{ short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9,i10,i11,i12,i13,i14,i15,i16,i17,i18,i19,i20,i21,i22,i23; } gsTemp60i,gsTemp60hi,gsT60B1i,gsT60F1i;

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

int  fnFetchData_Temp6();   /* 取得stemp6表格資料的FETCH指令 */
int  fnFetchData_Temp60();  /* 取得stemp60表格資料的FETCH指令 */

int fnCheckDateT6();        /* stemp6  表格資料的日期檢核 */
int fnCheckDateT60();       /* stemp1 表格資料的日期檢核 */ 


int fnCheckDiffSDT6();      /* stemp6  表格資料的連續性檢核 */  
int fnCheckDiffSDT60();     /* stemp1  表格資料的連續性檢核 */  

int fnCheckMaxMinT6();      /* stemp6  表格資料的最大最小限值檢核 */  
int fnCheckMaxMinT60();     /* stemp1 表格資料的最大最小限值檢核 */  


void exeOneStation(); //執行單一測站檢核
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


/* stemp6表格資料的日期檢核，若無誤則傳回0，若日期格式有誤則回傳 1 */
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


/* 檢測Temp60表格資料的年、月、日，若無誤則傳回0，若日期格式有誤則回傳 1 */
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

/* stemp1表格單一資料列24筆資料的最大最小限值檢核,若超出，則將資料旗標更新為QC='A' */ 
int fnCheckMaxMinT60() {
  int i;
  int   *pT;
  short *pTi;
  char strSQL[2000];  
  
  pT= &gsTemp60.h0;     
  pTi = &gsTemp60i.i0;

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

/* stemp6表格資料單一資料列10筆資料的最大最小限值檢核,若超出，則將資料旗標更新為QC='A' */ 
int fnCheckMaxMinT6() {
  int i;
  int   *pT6;
  short *pT6i;
  char strSQL[2000];  
  
  pT6= &gsTemp6.m0;     
  pT6i = &gsTemp6i.i0;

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

/* New_stemp6表格單筆資料連續性檢核副程式 */
int fnCheckDiffSDT6()
{  
  int diff1,diff2;
  int i,Difmx,Sd;
  int   *pT6,*pT6B1,*pT6F1;
  short *pT6i,*pT6B1i,*pT6F1i;

  /* 當資料表為mrbank.stemp6時  一列的最小時間單位為時 */
  /* m0時需比對前一小時最後一筆資料 */
  /* m9時需比對後一小時第一筆資料 */
  pT6    = &gsTemp6.m0;     pT6i = &gsTemp6i.i0;
  pT6B1 = &gsT6B1.m0;   pT6B1i= &gsT6B1i.i0;
  pT6F1 = &gsT6F1.m0;   pT6F1i= &gsT6F1i.i0;
  
  //Difmx=gDifmx;
  //Sd=gSd;
    
  /*min0..min9 連續性差值計算及檢核 */     
  i=0;
  //printf("test!\n");
  //printf("check:%d,%d,%d\n",pT6[0],pT6B1[9],gDifmx  );
  if ( pT6i[0] != -1 ) {
        if (( pT6B1i[9] == -1) && (pT6i[1] != -1)){
          if (abs(pT6[1]-pT6[0])> gDifmx) return 1; //無前一筆資料時，與後一筆之差值大於差值檢核值
        }
        else if (( pT6B1i[9] != -1) && (pT6i[1] != -1)){ //前後都有值時
          diff1=pT6[0]-pT6B1[9];
          diff2=pT6[1]-pT6[0];
          if (abs(diff1)>gDifmx && abs(diff2)>gDifmx && diff1*diff2 <0) return 1; 
        }   
        else if (( pT6B1i[9] != -1) && (pT6i[1] == -1)) //無後一筆資料時
          if (abs(pT6[0]-pT6B1[9])> gDifmx) return 1;  
          
          //printf("check:%d,%d,%d\n",pT6[0],pT6B1[9],gDifmx  );
  }  
  //i=1 to 8;
  for (i=1;i<9;i++) {  
     
     if ( pT6i[i] != -1 ) {
        if (( pT6i[i-1] == -1) && (pT6i[i+1] != -1)) { 
          if (abs(pT6[i+1]-pT6[i])> gDifmx) return 1;
        }  
        else if (( pT6i[i-1] != -1) && (pT6i[i+1] != -1)){
          diff1=pT6[i]-pT6[i-1];
          diff2=pT6[i+1]-pT6[i];
          if (abs(diff1)>gDifmx && abs(diff2)>gDifmx && diff1*diff2 <0)   return 1; 
        }   
        else if (( pT6i[i-1] != -1) && (pT6i[i+1] == -1))
          if (abs(pT6[i]-pT6[i-1])> gDifmx) return 1;
     }
  }  
  //i=9;
  if ( pT6i[9] != -1 ) {
        if (( pT6i[8] == -1) && (pT6F1i[0] != -1)){
           if (abs(pT6F1[0]-pT6[9])> gDifmx) return 1;
        }   
        else if (( pT6i[8] != -1) && (pT6F1i[0] != -1)){
          diff1=pT6[9]-pT6[8];
          diff2=pT6F1[0]-pT6[9];
          if (abs(diff1)>gDifmx && abs(diff2)>gDifmx && diff1*diff2 <0)   return 1; 
        }   
        else if (( pT6i[8] != -1) && (pT6F1i[0] == -1))
          if (abs(pT6[9]-pT6[8])> gDifmx) return 1;
  }  
  return 0;
}

/*T60 stemp1表格單筆資料連續性檢查副程式,若超出，則將資料旗標更新為QC='B' */ 
int fnCheckDiffSDT60()
{
  int diff1,diff2;
  int   *pT,*pTB1,*pTF1;
  short *pTi,*pTB1i,*pTF1i;
  int i,Difmx,Sd;  
  
  /* 當資料表為mrbank.stemp1時  一列的最小時間單位為時 */
  /* 檢測點的潮位值變數，pT,pTB1,pTF1為當日、前後一日的潮位值變數 */
  pT    = &gsTemp60.h0;     pTi= &gsTemp60i.i0;
  pTB1  = &gsT60B1.h0;   pTB1i= &gsT60B1i.i0;
  pTF1  = &gsT60F1.h0;   pTF1i= &gsT60F1i.i0;

  Difmx=gDifmx;
      
  /*hr0..hr23 誤差值計算及檢核 */     
  // i=0;
  // printf("check:%d,%d,%d\n",pT[0],pTB1[23],gDifmx  );
  // printf("check:%d,%d,%d\n",pTi[0],pTB1i[23],pTi[1]  );  
  if ( pTi[0] != -1 ) {
        if (( pTB1i[23] == -1) && (pTi[1] != -1)){
          if (abs(pT[1]-pT[0])> Difmx) return 1;
        }
        else if (( pTB1i[23] != -1) && (pTi[1] != -1)){
          diff1=pT[0]-pTB1[23];
          diff2=pT[1]-pT[0];
          if (abs(diff1)>Difmx && abs(diff2)>Difmx && diff1*diff2 <0)   return 1; 
        }   
        else if (( pTB1i[23] != -1) && (pTi[1] == -1))
          if (abs(pT[0]-pTB1[23])> Difmx) return 1;
        // printf("check:%d,%d,%d\n",pT[0],pTB1[23],gDifmx  );   
  }  
  //i=1 to 22;
  for (i=1;i<23;i++) {  
     if ( pTi[i] != -1 ) {
        if (( pTi[i-1] == -1) && (pTi[i+1] != -1)){
          if (abs(pT[i+1]-pT[i])> Difmx) return 1;
        }
        else if (( pTi[i-1] != -1) && (pTi[i+1] != -1)){
          diff1=pT[i]-pT[i-1];
          diff2=pT[i+1]-pT[i];
          if (abs(diff1)>Difmx && abs(diff2)>Difmx && diff1*diff2 <0)   return 1; 
        }   
        else if (( pTi[i-1] != -1) && (pTi[i+1] == -1))
          if (abs(pT[i]-pT[i-1])> Difmx) return 1;
     }
  }  
  //i=23;
  if ( pTi[23] != -1 ) {
        if (( pTi[22] == -1) && (pTF1i[0] != -1)){
          if (abs(pTF1[0]-pT[23])> Difmx) return 1;
        }
        else if (( pTi[22] != -1) && (pTF1i[0] != -1)){
          diff1=pT[23]-pT[22];
          diff2=pTF1[0]-pT[23];
          if (abs(diff1)>Difmx && abs(diff2)>Difmx && diff1*diff2 <0)   return 1; 
        }   
        else if (( pTi[22] != -1) && (pTF1i[0] == -1))
          if (abs(pT[23]-pT[22])> Difmx) return 1;
  }  
  return 0;

}
/*S60 取得stemp1表格前後1日的潮位資料 */
void fnGetTemp60BF() {
    /* 依 gTab,gStid,gYY,gMM,gDD 參數 取得前後-1,1日的資料 */
     long yyyymmdd; 
     int yy,mm,dd,yymmdd;
     int i,j,k;
   
     /* 將指標值設為-1 */     
     for (i=0;i<24;i++) { *(&gsT60B1i.i0+i)=-1; *(&gsT60F1i.i0+i)=-1; }
      
     /* 取得 -1日的年月日:yy,mm,dd */
     //j=2;k=1;  

     yyyymmdd=gYYYY*10000+gMM*100+gDD; 
     /* printf("yyyymmdd=%ld,gYYYY=%d\n",yyyymmddhh,gYYYY); */
     yymmdd=fnDateAdd(yyyymmdd,-1);
     yy=yymmdd/10000; mm=(yymmdd/100) % 100;dd=yymmdd % 100;
     /* if(gDebug==1) printf("get yy=%d,mm=%d,dd=%d\n",yy,mm,dd); */

     /* 產生取得 -1日 的SQL指令 */
     sprintf(gstrSQL,"select a.hr0,a.hr1,a.hr2,a.hr3,a.hr4,a.hr5,a.hr6,a.hr7,a.hr8,a.hr9,a.hr10,a.hr11,a.hr12,a.hr13,a.hr14,a.hr15,a.hr16,a.hr17,a.hr18,a.hr19,a.hr20,a.hr21,a.hr22,a.hr23 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and z=0 and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s  where stid='%s' and QC>='A' and QC <='Z' and z=0 and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and z=a.z and max(qc)=a.qc) ");
    
     if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此 -1日 條件之資料\n",gTab);            
          } else { 
            for (i=0;i<24;i++) {
               *(&gsT60B1i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT60B1.h0+i)=atoi( row[i] ? row[i] : "0") ;
               //printf("%s,%d,%d\n",row[i],*(&gsT60B1i.i0+i),*(&gsT60B1.h0+i));  
               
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
     sprintf(gstrSQL,"select a.hr0,a.hr1,a.hr2,a.hr3,a.hr4,a.hr5,a.hr6,a.hr7,a.hr8,a.hr9,a.hr10,a.hr11,a.hr12,a.hr13,a.hr14,a.hr15,a.hr16,a.hr17,a.hr18,a.hr19,a.hr20,a.hr21,a.hr22,a.hr23 ");      
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and QC <='Z' and z=0 and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists (select 1 from %s  where stid='%s' and QC>='A' and QC <='Z' and z=0 and year=%d and month=%d and day=%d ",gTab,gStid,yy,mm,dd);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day having stid=a.stid and year=a.year and month=a.month and day=a.day and z=a.z and max(qc)=a.qc) ");
    
     if(gDebug==1) fnCheckSQL(gstrSQL);
     
     if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);
          if (row==NULL) {
            if (gDebug==1) printf("%s資料表中無此 +1日 條件之資料\n",gTab);            
          } else { 
            for (i=0;i<24;i++) {
               *(&gsT60F1i.i0+i)= row[i] ? 0 : -1 ;
               *(&gsT60F1.h0+i)=atoi( row[i] ? row[i] : "0") ;
            }
          } 
        }
        mysql_free_result(result);
     }          
}
  
/* 取得stemp6表格前後1小時的潮位資料 */
void fnGetTemp6BF() {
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
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and z=0 and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day,hour having stid=a.stid and year=a.year and month=a.month and day=a.day and hour=a.hour and z=a.z and max(qc)=a.qc ) ");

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
     sprintf(gstrSQL+strlen(gstrSQL)," from %s a where stid='%s' and QC>='A' and z=0 and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," and exists ( select 1 from %s where stid='%s' and QC>='A' and QC <='Z' and year=%d and month=%d and day=%d and hour=%d ",gTab,gStid,yy,mm,dd,hh);
     sprintf(gstrSQL+strlen(gstrSQL)," group by stid,year,month,day,hour having stid=a.stid and year=a.year and month=a.month and day=a.day and hour=a.hour and z=a.z and  max(qc)=a.qc ) ");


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

/* 海溫資料的SQL語法產生副程式 */
void fnSetTcolumns()

{   int i,j,m;
    char sdate[8],edate[8];

    /* 若資料表為mrbank.stemp6 時 */ 
    if (strcmp(gTab,"mrbank.stemp6") == 0) {

      strcpy(gDynstmt,"select a.stid,a.qc,a.year,a.month,a.day,a.hour");
      for(j=10,i=0; i<j; sprintf(gDynstmt+strlen(gDynstmt),",a.min%d",i++));
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join ( select stid,max(qc) as qc,year,month,day,hour from %s where stid='%s' and qc>='A' and qc <='Z' and z=0 ",gTab,gTab,gStid);

      /* 加入日期條件 */   
      if (gDate1==gDate2)
         fnPutDate("=",gDate1,gDs1);
      else {
         fnPutDate(">=",gDate1,gDs1);
         fnPutDate("<=",gDate2,gDs2);
      }
     
      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,year,month,day,hour) b on a.stid=b.stid and a.year=b.year and a.month=b.month and a.day=b.day and a.hour=b.hour and a.qc=b.qc and a.z=0 ");

      /* 排序 */
      strcat(gDynstmt," order by 1,3,4,5,6 for update");   

     /* 若資料表為mrbank.stemp1 時 */ 
    } else if (strcmp(gTab,"mrbank.stemp1") == 0 ) {
      strcpy(gDynstmt,"select a.stid,a.qc,a.year,a.month,a.day");
      for(i=0; i<24; sprintf(gDynstmt+strlen(gDynstmt),",a.hr%d",i++));
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join (select stid,max(qc) as qc,year,month,day from %s where stid='%s' and qc>='A' and qc <='Z' and z=0 ",gTab,gTab,gStid);

      /* 加入日期條件 */   
      if (gDate1==gDate2)
         fnPutDate("=",gDate1,gDs1);
      else {
         fnPutDate(">=",gDate1,gDs1);
         fnPutDate("<=",gDate2,gDs2);
      }
      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,year,month,day ) b on a.stid=b.stid and a.year=b.year and a.month=b.month and a.day=b.day and a.z=0 ");

      /* 排序 */
      strcat(gDynstmt," order by 1,3,4,5 for update ");   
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

int fnFetchData_Temp6() {
  //EXEC SQL FETCH cSpoolData INTO :gStid,:gQC,:gYYYY,:gMM,:gDD,:gHH,:gsTemp6:gsTemp6i;}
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
           //*(&gsTemp60.h0+i)=0;            
           *(&gsTemp6i.i0+i)=-1; 
         }
         else
         {
           *(&gsTemp6.m0+i)=atoi(row[i+6] ? row[i+6] : "0" ); 
           *(&gsTemp6i.i0+i)=0; 
         }
      }
     return TRUE;       
  }    
  
}  

int fnFetchData_Temp60(){
  int i;
  
  //EXEC SQL FETCH cSpoolData INTO :gStid,:gQC,:gYYYY,:gMM,:gDD,:gsTemp60:gsTemp60i;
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
           //*(&gsTemp60.h0+i)=0;            
           *(&gsTemp60i.i0+i)=-1; 
         }
         else
         {
           *(&gsTemp60.h0+i)=atoi(row[5+i] ? row[5+i] : "0" ); 
           *(&gsTemp60i.i0+i)=0; 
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
  
      /* 若資料表為mrbank.stemp6 時 */
      if (strcmp(gTab,"mrbank.stemp6") == 0) {
        if(gDebug==1) printf("run fnGetData for mrbank.stemp6..\n");

        /* 逐筆取得資料開始 */
        while(fnFetchData_Temp6()) {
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
          if (chkstep==0 && gIdmax != -1 && gIdmin != -1 ) {             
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
             fnGetTemp6BF();          // 取得該時段前後6min時刻的海温資料 
             chkstep=fnCheckDiffSDT6();  // 計算是否超過誤差量，若超過則更新QC='B'
             
             if (chkstep==1) {
               sprintf(gstrSQL,"update %s set QC='B' where stid='%s' and year=%d and month=%d and day=%d and hour=%d and QC='%s'",gTab,gStid,gYYYY,gMM,gDD,gHH,gQC);                                    
               if ( gWQC==1 ){                              
                  if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); }                      
               printf("tab=%s,stid=%s,%d/%d/%d:%d=>QC='B'超過連續性檢核誤差量\n",gTab,gStid,gYYYY,gMM,gDD,gHH);                    
             }
             else if(gDebug==1) printf("連續性誤差量檢核...Ok\n");                     
          }                       
        }                            
      }                  
    }
    /* 若資料表為mrbank.stemp1 時 */
    if (strcmp(gTab,"mrbank.stemp1") == 0 ) {

       /* 逐筆取得資料開始 */
       // for(fnFetchData_Temp60(); /*!sqlca.sqlcode*/; fnFetchData_Temp60()) {
       while( fnFetchData_Temp60()){
          chkstep=0;
          fnTrim(gStid);
          if (gDebug==1) printf("gStid=%s,gQC=%s, gYYYY=%d,gMM=%d,gDD=%d\n",gStid,gQC,gYYYY,gMM,gDD);                     

          /* 日期格式檢核 */ 
          chkstep=fnCheckDateT60(); 
          if (chkstep==1) {
             if (strcmp(gTab,"mrbank.stemp1") == 0)           
                {
                  sprintf(gstrSQL,"update mrbank.stemp1 set QC='D' where stid='%s' and year=%d and month=%d and day=%d and QC='%s'",gStid,gYYYY,gMM,gDD,gQC);                                    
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
           
           /* 此測站有設定連續性誤差量時才進行檢核 */   
           if (chkstep==0 && gIdifmx != -1 ) {  
             fnGetTemp60BF(); /* 取得該時段前後1小時時刻的海温資料 */
             chkstep=fnCheckDiffSDT60();  /* 計算是否超過差值限值，若超過則更新QC='B' */                       
             if (chkstep==1) {
                 //EXEC SQL UPDATE mrbank.stemp1 set QC='B' WHERE CURRENT OF  cSpoolData;     
                 //EXEC SQL UPDATE mrbank.xstemp1 set QC='B' WHERE CURRENT OF  cSpoolData;                                    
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
    /* 關閉指標連線 */
}

void PrintVersion() {
        printf("\n海溫自動品管程式\nVersion 0.02_20220424(stemp6)\n輸入格式 [-c][-w] 測站代碼[+all][+offer] [起始時間] [結束時間]  \n");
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
    if (gDebug) {
      printf("gDebug=%d\n",gDebug);
      printf("gWQC=%d\n",gWQC);
      printf("gStid=%s\n",gStid);
      printf("gALL=%d,gOFFER=%d\n",gALL,gOFFER);
      printf("gDate1=%d,gDdate2=%d\n",gDate1,gDate2);
    }  

}


// 執行+ALL測站檢核 
void exeALLStation() {
     
     int num_rows,i,Date1,Date2;
     char **stidlist;
 
     strcpy(gTab,"mrbank.stemp6");

     //取得測站列表,僅取stemp6
     sprintf(gstrSQL,"select distinct stid from stdata where flag='s' and (tab='mrbank.stemp6') ");
     //取得測站列表
     //sprintf(gstrSQL,"select distinct stid from stdata where flag='s' and (tab='mrbank.stemp6' or tab='mrbank.stemp1') ");     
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
  strcpy(gFlag,"s");
  gFlag[1]=0;
  
 
  /*...*/
  /* 輸入stid 情形 */
  if ((gALL+gOFFER)==0){
    printf("\n執行單一測站檢核 Stid=%s\n",gStid);
    exeOneStation();
  }  
  else if (gALL==1) {  
    printf("\n執行所有測站檢核+all(stemp6)\n");
    exeALLStation();
  }  
  else if (gOFFER==1){
    printf("\n執行OFFER測站檢核+offer(stemp6)\n");  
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

