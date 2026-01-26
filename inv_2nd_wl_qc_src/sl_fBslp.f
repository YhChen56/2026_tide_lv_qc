      Program sl_deBadSlope
!  2021.02.23 : reading slope unit (cm/min) from .slp file & slpC
!  LinSF, 2020.11.03
!  de- spike & LLW by slope-criteria
!  slope unit = m/min
      parameter (md=10000000,mt=10000,na=7)
      character*80 ifn,tfn,ofn,sid*5,arg(na)
      character*12 cT(md),cT0,cT1,cTg
      integer kTC(mt)        !  kTC() : Typhoon ID
      real sl(md),slp(md)
      real*8 gD,gD0(mt),gD1(mt)
      data bad /-99./

      bad= bad/100.
     
      do k =1,na
        call getarg(k,arg(k))
      end do
      sid=arg(1)
      read (arg(2),*) nBad
      read (arg(3),*) slpC
      slpC=slpC/100.
      read (arg(4),*) factor
      read (arg(5),*) slpAT
      slpAT=slpAT/100.
      ifn=arg(6)
      ofn=arg(7)
c     write(6,*) nBad
c     write(6,*) slpC
c     write(6,*) factor
c     write(6,*) slpAT
c     write(6,'(a)') trim(ifn)
c     write(6,'(a)') trim(ofn)

      nt=0
      goto 5
!  read typhoon alarm period
      iTmin=60*24* 1  ! forward & backward n days
      tfn='/home/linsf/Typhoon/CWBweb/typhoon.lst'
      k=1
      open (11,file=tfn,status='old',err=12)
      write(6,'(a)') trim(tfn)
  11  read (11,111,end=911) kYear,kTC(k),cT0,cT1
 111  format(i4,2x,i6,2(2x,a12))
      call TM_sub(cT0,cTg,iTmin)
      call TM_c2gd(cTg,gD0(k))
      call TM_add(cT1,cTg,iTmin)
      call TM_c2gd(cTg,gD1(k))
      k=k+1
      if(k.ge.mt) then
        write(6,'(a)') '  The typhoon dimension (mt) is too small.'
        stop
      end if
      goto 11
 911  close(11)
  12  nt=k-1
      write(6,*) ' read', nt, ' Typhoon data.'

!  read slope of tidal height data 
!  slope: slp(i) = abs(sl(i)-sl(i-k))/dT, dT<=60min
   5  open (1,file=ifn,status='old')
      i=1
  10  read (1,110,end=910) cT(i), slp(i), sl(i)
 110  format(a12,3f8.3)
      slp(i)=slp(i)/100.   ! change cm/min to m/min
      i=i+1
      if(i.ge.md) then
        write(6,'(a)') 'The data dimension (md) is too small.'
        stop
      end if
      goto 10
 910  close(1)
      nd=i-1
c     write(6,*) nd

      open (2,file=ofn,status='unknown')
 210  format(a,',',a12,',',a12,',',a1,3f8.3)

!  slp(i) ~ 0. and n >= nBad
!  slp <= slpmin = 0.001m/6min = 0.00017 for truncation error
      slpmin = 0.0002
      i=0
      n=0
  20  if(i.ne.0 .and. n.ge.nBad) 
     +  write(2,210) trim(sid),cT(i0),cT(i1),'F'
      n=0
  30  i=i+1
      if(i.gt.nd) goto 40
      if(abs(slp(i)).ge.slpmin) goto 20
      if(n.eq.0) i0=i
      n=n+1
      i1=i
c     write(96,'(i5,2(i10,2x,a12))') n,i,cT(i),i0,cT(i0)
      if(i.eq.nd) goto 20
      go to 30
  
c  de-Spike
  40  slpD=0.
      do 50 i=1,nd
      if(slp(i).eq.bad) goto 50
      call TM_c2gd(cT(i),gD)
      slpD=slpC*factor  
      do it=1,nt
        if(gD.ge.gD0(it) .and. gD.le.gD1(it)) then
          slpD=slpC*factor+slpAT
          goto 45
        end if
      end do
c 45  write(6,*) i,slp(i),slpD 
  45  if(abs(slp(i)).le.slpD) goto 50
      im1=max(1,i-1)
      im2=max(1,i-2)
      ip1=min(nd,i+1)
      if(slp(i).eq.slp(im1) .and. slp(im2).eq.bad) goto 50
      if(slp(im2).eq.bad .and.
     +   abs(slp(im1)).le.slpD .and.
     +   abs(slp(ip1)).le.slpD) then
c       write(2,210) trim(sid),cT(im1),cT(im1),'E'
      else
c       write(2,210) trim(sid),cT(i),cT(i),'E',slp(i)*100.
        write(2,210) trim(sid),cT(i),cT(i),'E'
      endif
  50  continue
      close(2)
      stop

 951  write(6,'(a)') 'dBslp.din is not found.'
      stop
      end 

      include './TM.sub'

