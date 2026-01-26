      Program sl_slope
!  S.F. Lin
!  2021.02.23: change unit to cm/min, and output order to cT,slope,sl
!  slope unit = m/min
      parameter (md=10000000)
      character*80 ifn,ofn,cT(md)*12
      real sl(md),slp(md)
      data bad /-99./
      
      NARG=IARGC()
      IF(NARG.ne.2) THEN
        WRITE(*,805)
 805    FORMAT(/' USAGE: program ARG1 ARG2 ARG3 ...                   ',
     +         /'        ARG1 = Input:  Tide  FILENAME                ',
     +         /'        ARG2 = Output: Slope FILENAME                ',
     +         /'               slope unit = cm/min                   ',
     +         /)
        STOP
      END IF
      call getarg(1,ifn)
      call getarg(2,ofn)

      open (1,file=ifn,status='old')
      do i=1,md
        read (1,110,end=910) cT(i), sl(i)
 110    format(a12,2f8.3)
      end do   
      write(6,*) 'Input Tide filename data length >',md 
      stop
 910  close(1)
      nd=i-1

!  slope slp(i) = abs(sl(i)-sl(ip=i-k))/dT, dT<=60min
      slp=bad
      do 20 i=2,nd
        if(sl(i).eq.bad) goto 20
        ip=i
  15    ip=ip-1
        if(ip.le.0) goto 20
        call TM_dif(cT(i),cT(ip),idt)
        if(idt.gt.60) goto 20
        if(sl(ip).eq.bad) goto 15
        slp(i)=(sl(i)-sl(ip))/float(idt)*100.
  20  continue

      open (2,file=ofn,status='unknown')
      do i=1,nd
        ip1=min(i+1,nd)
        if(sl(i).ne.bad .and. slp(i).eq.bad 
     +    .and. slp(ip1).ne.bad) slp(i)=slp(ip1)
        write(2,110) cT(i),slp(i),sl(i)
      end do
      close(2)
       
      stop
      end
      include '/home/linsf/OceanLin/Routine/TM.sub'
