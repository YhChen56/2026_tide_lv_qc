      Program gap_6min
! 2018.06.10 : add to check the repeat data
      character did*5, ifn*40, ofn*40, fmt*40, cdat*80
      character*12 cTime,cTime0,cTime1,cT,cT1
      data bad /-99.0/

      NARG=IARGC()
      IF(NARG.ne.5) THEN
        WRITE(*,805)
 805    FORMAT(/' USAGE: program ARG1 ARG2 ARG3 ...                   ',
     +         /'        ARG1 = INPUT FILENAME                        ',
     +         /'        ARG2 = OUTPUT FILENAME                       ',
     +         /'        ARG3 = Begin  Time   (cTime0)                ',
     +         /'        ARG4 = Ending Time   (cTime1)                ',
     +         /'        ARG5 = Time Interval (Minute)                ',
     +         /' ps. cTime must had been sorted by sl_sorterr        ',
     +         /)
        STOP
      END IF

c     cTime0='201401010000'
c     cTime1='201412312354'
      call getarg(1,ifn)
      call getarg(2,ofn)
      call getarg(3,cTime0)
      call getarg(4,cTime1)
      call getarg(5,cTime )
c     write(6,*) cTime0
c     write(6,*) cTime1
      if(lgt(cTime0,cTime1)) then
        write(6,'(10(a))') 'Error: ',cTime0,' >= ',cTime1
      end if
      read (cTime,*) idelmin

      open (1,file=ifn,status='old',err=920)
      read (1,'(a)',end=930) cdat
      backspace(1)
      open (2,file=ofn,status='unknown')

c     call rdfmtA(cdat,fmt)
      fmt='(a12,f8.3)'
      read (1,fmt,end=910) cTime,v
c     write(6,*) cTime
      if(cTime.ne.cTime0) then
        cT=cTime0
        do while(cT.ne.cTime)
          write(2,fmt) cT,bad
          call TM_add(cT,cT1,idelmin)
          cT=cT1
c         write(6,*) cT
        end do
      end if
      write(2,fmt) cTime,v
      cT=cTime

  10  read (1,fmt,end=910) cTime,v
c     write(6,*) cTime
! 2018.06.10
      if(cTime.eq.cT) goto 10
      call TM_add(cT,cT1,idelmin)
      if(cT1.ne.cTime) then
        cT=cT1
        do while(cT.ne.cTime)
          write(2,fmt) cT,bad
          call TM_add(cT,cT1,idelmin)
          cT=cT1
        end do
      end if
      write(2,fmt) cTime,v
      cT=cTime
      if(cT.ne.cTime1) goto 10

 910  continue 
      do while(cT.ne.cTime1) 
        call TM_add(cT,cT1,idelmin)
        cT=cT1
        write(2,fmt) cT,bad
      end do
      
      close(1)
      close(2)
      stop
 
 920  write(6,*) ifn, 'is not found'
      stop
 930  write(6,*) ifn, 'is empty'
      stop
      end

      include '/home/linsf/OceanLin/Routine/TM.sub'
