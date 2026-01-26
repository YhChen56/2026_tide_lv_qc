      program rdtxt6min
!  2022: didn't check the QC code
!  2021.09.27: Lin, S. F.
!  txt file as the followings
!  [*stid,yyyymmddhh,:00,:06,:12,:18,:24,:30,:36,:42,:48,:54,QC]
!  1146,2017010200,1629,1709,1709,1840,1892,1941,1979,2009,2028,2040,Q

      parameter(nh=10)
      character ymdh*10, txt*120
      character ifn*80, ofn*80, chl*2, csl(nh)*6, sid*5, sido*5
      real sl(nh)
      data bad /-99./

      NARG=IARGC()
      IF(NARG .NE. 2) THEN
        WRITE(*,803)
 803    FORMAT(/' USAGE: XXXXXXXX ARG1 ARG2 ARG3 ...',
     +         /'        ARG1 = INPUT FILENAME (from CWB, 13406.txt)',
     +         /'        ARG2 = OUTPUT FILENAME (13406.6min) ')
        STOP
      END IF
      call getarg(1,ifn)
      call getarg(2,ofn)

      open(1,file=ifn,status='old')
      open(2,file=ofn,status='unknown')
  10  read(1,'(a)',end=910) txt
      if(txt(1:1).eq.'*') goto 10
      lc=lnblnk(txt)
      i0=1
      ic=index(txt(i0:lc),',')
      i1=ic-1
c     write(6,*) ic,i0,i1
      read(txt(i0:i1),'(a)') sid
c     write(6,'(a)') sid
      i0=ic+1
      ic=index(txt(i0:lc),',')+ic
      i1=ic-1
c     write(6,*) ic,i0,i1
      read(txt(i0:i1),'(a)') ymdh
c     write(6,'(a)') ymdh
      do j=1,nh
        i0=ic+1
        ic=index(txt(i0:lc),',')+ic
        i1=ic-1
c       write(6,*) ic,i0,i1
        if(i1.lt.i0) then
          sl(j)=bad
        else
          read(txt(i0:i1),*,err=920) isl
          sl(j)=float(isl)/1000.
        end if
        iMi=(j-1)*6
c       write(6,'(i2,f8.3)') iMi,sl(j)
        write(2,210) ymdh,iMi,sl(j)
 210    format(a10,i2.2,f8.3)
      end do
      go to 10
 910  close(1)
      close(2)
      stop

 920  write(6,610) ymdh,j,' data is not correct.'
 610  format(a10,i4,2x,a6,a)
      stop
      end
       
