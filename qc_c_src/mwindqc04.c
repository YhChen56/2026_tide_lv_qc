/************************************************************************************
  編繹指令:  makemysql mwindqc
  windeqc程式的資料處理原則
  1.程式所需參數為 測站代碼、起始時間、結束時間  stid, sdate, edate
  
  Wind表格單筆資料的最大最小限值檢核,若超出，則將資料旗標更新為QC='A'
  
  檢核平均風風速介於0~60m/s 
  檢核核平均風風速<0.2m/s時，風向須為null"
  檢核平均風風向0~360度 
  
  Ver:001  2023/08/20
  Ver:002  2023/09/14 設定篩選 QC<=A  QC>=Z 條件資料品管   
                      修正 +all 選項 加入mrbank.st資料表中 kind='6'的潮位站 為篩選條件
  Ver:003  2023/12/10 將品管條件值改以常數值設定
  Ver:004  2024/07/02 修正gStid變數的宣告,避免資料無更新 
  

*************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <mysql.h>
#include <mysql_time.h>

const int cVMmax=600;
const int cVMmin=2;
const int cVDmax=360;

/* 全域變數宣告 */
static char  gstrSQL[2000];   /* SQL指令字串變數 */
static char  gDynstmt[2000];  /* SQL指令字串變數 */
static char gstrSQL0[1800];   /* SQL指令字串變數 */
static char gstrSQL1[1800];   /* SQL指令字串變數 */
static char  gTab[21];        /* 資料表格名稱 */
static char  gTabh[21];       /* 資料表格名稱 */
static char  gFlag[2];        /* 資料旗標 */
static char  gStid[7];        /* 測站代碼 */
static char  gMdhn[2];        /* 最小時間格式 */
static char  gQC[2];          /* 資料品質 */
static char gQCcla[51];      /* qc條件字串 */
static char gQCbuf[51];      /* qc條件字串 */
int   gDate1;          /* 起始日期變數 */ 
int   gDate2;          /* 結束日期變數 */
static int   gDs1;            /* 起始日期的位數 */
static int   gDs2;            /* 結束日期的位數 */
int   gFreq;           /* 施測頻率 */
int   gChkDate;        /* 檢核日期格式的變數，其值為-1時，表日期格式有誤 */ 
int   gDateChkStatus;  /* sql_error 對 日期檢核的排除旗標 */
int   gDebug;          /* 設定執行狀況是否為debug模式，當值為1時，為debug模式，提供顯示一些debug資訊 */
int   gYYYY,gMM,gDD,gHH,gMi,gSe; /*單一筆資料的年、月、日、時、分、秒變數 */

int   gSdmulti=3; 
char  gDateStr[15];          /* Tide表格 時間字串 YYYYMMDDHHMISS */
int   gWQC;            /* 值為0時僅Check不寫入,值為1時Check&更改QC值 */
int   gALL;
int   gOFFER;


MYSQL_RES *gResult;
static MYSQL *gconn;                   /* pointer to connection handler */
static MYSQL_ROW grow;
static MYSQL_RES *gres_set;
static int gZ;
static int gMI;              /* 時間:分 */
static int gZZ;

static short gIndPtrNull=0;
static int   *gDataPtr,*gMPtr;
static short *gIndPtr,*gIPtr;



/* 自訂結構定義 */

struct { int sqlcode;} sqlca;

struct{ int vm,dm,vg,vms,vgs;} gsWindData;
struct{ short vm,dm,vg,vms,vgs;} gsWindi;


struct{ int m0,m1,m2,m3,m4,m5,m6,m7,m8,m9; }   gsTide6,gsTide6h,gsT6S50,gsT6P25,gsT6S25,gsT6P50;
struct{ short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9; } gsTide6i,gsTide6hi,gsT6S50i,gsT6P25i,gsT6S25i,gsT6P50i;

struct{ int h0,h1,h2,h3,h4,h5,h6,h7,h8,h9,h10,h11,h12,h13,h14,h15,h16,h17,h18,h19,h20,h21,h22,h23;} gsTide60,gsTide60h,gsT60[6]; 
struct{ short i0,i1,i2,i3,i4,i5,i6,i7,i8,i9,i10,i11,i12,i13,i14,i15,i16,i17,i18,i19,i20,i21,i22,i23; } gsTide60i,gsTide60hi,gsT60i[7];

/* 函式宣告 */
void fnConnectMYSQL(char *username,char *password);
//void fnConnectORACLE(char *username,char *password);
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
void fnSetVcolumns(); /* 設定取得資料的SQL指令 */
void fnGetQCclause();
void fnGetData();           /* 取得資料主要副程式 */
void fnGetStitemQC();       /* 取得 stitemqc 品管變數值 */
void fnGetLastMonthDay();   /* 取得 前一個月的gDate1,gDs1,gDate2,gDs2*/


int  fnFetchData_Wind();    /* 取得Wind表格資料的FETCH指令 */
int  fnFetchData_V();    /* 取得Wind表格資料的FETCH指令 */
int fnCheckMaxMinV();       /* Wind  表格資料的最大最小限值檢核 */  

void exeOneStation();
void exeALLStation();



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




/* Wind表格單筆資料的最大最小限值檢核,若超出，則將資料旗標更新為QC='A' */ 
int fnCheckMaxMinV() {
  char strSQL[2000];  
  
  //const int cVMmax=600;
  //const int cVMmin=2;
  //const int cVDmax=360;

  /* 待檢核的Wind變數 gsWindData:gsWindi */   

  if(gDebug==1) printf("進行VM,DM檢核!(gStid=%s,%s,VM=%d:%hd,DM=%d:%hd)\n",gStid,gDateStr,gsWindData.vm,gsWindi.vm,gsWindData.dm,gsWindi.dm);

  /* 檢核平均風風速介於0~60m/s */ 
  /* 核核平均風風速<0.2m/s時，風向須為null" */ 
  if (gsWindi.vm != -1) {     
     if ( gsWindData.vm <0 || gsWindData.vm > cVMmax ) return 1;
     if ( gsWindData.vm < cVMmin && gsWindData.dm != -1 ) return 1;
     
  }   
  
  /* 檢核平均風風向0~360度 */ 
  if (gsWindi.dm  != -1 ) 
     if ( gsWindData.vm <0 || gsWindData.vm > cVDmax ) return 1;

  return 0;   
}

/* 潮位資料的SQL語法產生副程式 */
void fnSetVcolumns()

{   int i,j,m;
    char sdate[9],edate[9];

    if (strcmp(gTab,"mrbank.wind") == 0) {
    
      if (gDebug) printf("check step3\n");              
    
      /* 加入日期條件 */
      if      (gDs1==4) sprintf(sdate,"%4d0101",gDate1);
      else if (gDs1==6) sprintf(sdate,"%6d01",gDate1);
      else if (gDs1==8) sprintf(sdate,"%8d",gDate1);
      if      (gDs2==4) sprintf(edate,"%4d0101",gDate2);
      else if (gDs2==6) sprintf(edate,"%6d01",gDate2);
      else if (gDs2==8) sprintf(edate,"%8d",gDate2);          

      if (gDebug) printf("check step4\n");                
      
      strcpy(gDynstmt,"select a.stid,a.qc,date_format(a.time,'%Y%m%d%H%i%S') as datestr,DATE_FORMAT(a.time,'%Y') as year,DATE_FORMAT(a.time,'%m') as month,DATE_FORMAT(a.time,'%d') as day,DATE_FORMAT(a.time,'%H') as hour,DATE_FORMAT(a.time,'%i') as mi,a.z,a.vm,a.dm,a.vg,a.vms,a.vgs");
      //strcpy(gDynstmt,"select a.stid,a.qc,a.time,a.year,a.month,a.day,a.hour,a.z,a.vm,a.dm,a.vg,a.vms,a.vgs ");
      
      sprintf(gDynstmt+strlen(gDynstmt)," from %s a inner join (select stid,time,max(qc) as bqc from %s where stid='%s' ",gTab,gTab,gStid);
      //sprintf(gDynstmt+strlen(gDynstmt)," and time >= '%s' and time < DATE_ADD('%s',INTERVAL 1 DAY) group by stid,time) as b ",sdate,edate);
      //sprintf(gDynstmt+strlen(gDynstmt)," on a.stid=b.stid and a.time=b.time and a.qc=b.qc where A.stid='%s'",gStid);
      
      // printf("gDs1=%d,gDate1=%s,%d**********************",gDs1,sdate,gDate1);

      if (gDebug) printf("check step5\n");                
      
      sprintf(gDynstmt+strlen(gDynstmt), " and z=6 and time >= '%s' ",sdate);      
      if      (gDs2==4) sprintf(gDynstmt+strlen(gDynstmt), " and time < DATE_ADD('%s', INTERVAL 12 MONTH) ",edate);
      else if (gDs2==6) sprintf(gDynstmt+strlen(gDynstmt), " and time < DATE_ADD('%s', INTERVAL 1 MONTH) ",edate);
      else if (gDs2==8) sprintf(gDynstmt+strlen(gDynstmt), " and time < DATE_ADD('%s', INTERVAL 1 DAY) ",edate);

      sprintf(gDynstmt+strlen(gDynstmt)," group by stid,time  ");
      
      // sprintf(gDynstmt+strlen(gDynstmt),") as b on a.stid=b.stid and a.time=b.time and a.qc=bqc where a.stid='%s' and a.z=6 and %s ",gStid,gQCbuf);
      sprintf(gDynstmt+strlen(gDynstmt),") as b on a.stid=b.stid and a.time=b.time and a.qc=bqc where a.stid='%s' and a.z=6 and a.qc>='A' and a.qc<='Z' ",gStid);

      /* 排序 */
      strcat(gDynstmt," order by 1,3,2 for update ");  
      
      if (gDebug) printf("check step6\n");          
   }   
   if (gDebug) fnCheckSQL(gDynstmt);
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


/* 依 stid,flag 變數值為條件從stdata表格取得 tab,freq,mdhn 三個變數值 */
/*  新增取得調和分析表格 tab */
void fnGetTab()
{   //EXEC SQL select tab,freq,mdhn into :gTab from mrbank.stdata where stid=:gStid and flag=:gFlag;
    sprintf(gstrSQL,"select tab from mrbank.stdata where stid='%s' and flag='%s';",gStid,gFlag);
    //printf("%s\n",gstrSQL);
    if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn); else {
       MYSQL_RES *result = mysql_store_result(gconn);
        if (result == NULL) warn_with_error(gconn); else {
          MYSQL_ROW row = mysql_fetch_row(result);          
          if (row == NULL) {
             printf("mrbank.stdata資料表中無此stid,flag條件之資料! \n");             
             mysql_free_result(result);             
             exit(1);
          }
          else {          
            strcpy(gTab,row[0]);
          }
        }
        mysql_free_result(result);
    }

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

int fnFetchData_V()
{
  /*struct{ int vm,dm,vg,vms,vgs;} gsWindData;
    struct{ short vm,dm,vg,vms,vgs;} gsWindi; */
    if (gDebug) printf("check step Fetch-1\n");                
    int m=0;
    int iHH=8;
    grow = mysql_fetch_row(gResult);
    if (gDebug) printf("check step Fetch-2\n");                
    if (grow != NULL) {

      strcpy(gStid,grow[0]);
      strcpy(gQC,grow[1]);
      strcpy(gDateStr,grow[2]);
      gYYYY=atoi(grow[3]);
      gMM=atoi(grow[4]);
      gDD=atoi(grow[5]);
      gHH=atoi(grow[6]);
      gMi=atoi(grow[7]);
      gZZ=atoi(grow[8]);
      gDataPtr=&gsWindData.vm;
      gIndPtr=&gsWindi.vm;
      //printf("gYYYY=%d,grow[2]=%s\n",gYYYY,grow[2]);

      //printf("%-6s,%s\n",gStid,grow[0]);
      for(gMPtr=gDataPtr,gIPtr=gIndPtr; m++<=5; gMPtr++,gIPtr++)
      {
         //printf("%d,%s\n",iHH+m,grow[iHH+m]);
         *gMPtr=atoi(grow[iHH+m] ? grow[iHH+m] :"-1");
         *gIPtr= grow[iHH+m] ? 1 : -1 ;
         //printf("%d,%s,%d,%d\n",iHH+m,grow[iHH+m],gsWindData.vm,gsWindData.dm);
      }
      if (gDebug) printf("check step Fetch-3\n");                
      return true;

    }
    else
      return false;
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
      if (gDebug) printf("check step5-1\n");                      
    }
    if (strcmp(gTab,"mrbank.wind") == 0) {
        /* 逐筆取得資料 */
        if (gDebug) printf("check step5-2\n");                
        while( fnFetchData_V()) {
           chkstep=0;
           fnTrim(gStid);   
           if (gDebug==1) printf("gStid=%s,gQC=%s,gDateStr=%s\n",gStid,gQC,gDateStr); 
     
           /* 平均風速、風向值檢核 */   
           if (chkstep==0 ) { 
              if(fnCheckMaxMinV()==1) {
                 sprintf(gstrSQL,"update %s set QC='A' where stid='%s' and time=str_to_date('%s','%%Y%%m%%d%%H%%i%%s') and QC='%s' and z=%d ",gTab,gStid,gDateStr,gQC,gZZ);                                                                                
                 if ( gWQC==1 ) {  if (mysql_query(gconn, gstrSQL)) warn_with_error(gconn);
                 }
                 printf("tab=%s,stid=%s,%s (VM=%d,DM=%d)=>QC='A' 不符合風品管條件\n",gTab,gStid,gDateStr,gsWindData.vm,gsWindData.dm);                 
              }
              else if(gDebug==1) printf("平均風速、風向值檢核...Ok\n");                               
           }
           

        }

    }
    /* 關閉指標連線 */
}


/* 從datatab 取得qc及qcbuf條件 */
void fnGetQCclause() {

     MYSQL_RES *res_set;
     MYSQL_ROW row;
     sprintf(gstrSQL0,"select replace(qc,'\"',''),replace(qcbuf,'\"','') from mrbank.datatab where flag=binary'%s' and tab='%s' ",gFlag,gTab);
     //sprintf(gstrSQL0,"select qc,qcbuf from mrbank.datatab where flag=binary'%s' and tab='%s' ",gFlag,gTab);
     if (gDebug) printf("%s\r\n",gstrSQL0);
     if (mysql_query (gconn, gstrSQL0) != 0)  {
          printf ("Could not execute statement:\r\n");
          return;
     }
     res_set = mysql_store_result (gconn);
     row = mysql_fetch_row(res_set);
     if (row != NULL) {
        strcpy(gQCcla,row[0]);
        strcpy(gQCbuf,row[1]);
        sqlca.sqlcode=0;
     }
     else
        sqlca.sqlcode=-1;

     mysql_free_result (res_set);

}

void PrintVersion() {
        printf("\n風品管程式 Version 0.04_20240702\n輸入格式 [-c][-w] 測站代碼[+all][+offer] [起始時間] [結束時間]  \n");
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

     strcpy(gTab,"mrbank.wind");

     //取得測站列表
     sprintf(gstrSQL,"select distinct stid from stdata where flag='v' and tab='mrbank.wind' and stid in (select stid from st where kind='6') ");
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
     //fnGetStitemQC();
     fnGetQCclause();

     /* 產生sql查詢指令設定*/
     fnSetVcolumns();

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
  strcpy(gFlag,"v");
  gZZ=6;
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

