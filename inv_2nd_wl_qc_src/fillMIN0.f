      Program fill00
!  20210928: input filename = fgap
      parameter (md=10000000)
      character*12 cTg(md),cTp(md),cI(md)*1,sid*6,csl*6
      character*80 fng,fnp,fnf
      real slg(md),slp(md)
      data void /-99./

      call getarg(1,sid)
      fng=trim(sid)//'.fgap'
      fnp=trim(sid)//'.pre'
      fnf=trim(sid)//'.fMIN0'

      cI=' '
 110  format(a12,f8.3)
      open (1,file=fng,status='old')
      do i=1,md
        read (1,110,end=910) cTg(i),slg(i)
      end do
      write(6,610) md
 610  format('input data length must less than ',i6)
      stop
 910  close(1)
      ng=i-1

      open (2,file=fnp,status='old')
      do i=1,md
        read (2,110,end=920) cTp(i),slp(i)
      end do
      write(6,610) md
      stop
 920  close(2)
      np=i-1

      if(ng.ne.np) then
        write(6,*) fng,' & ',fnp,' data lengths are not equal.'
        stop
      end if

      do 10 i=2,ng-1
      if(cTg(i)(11:12).ne.'00') goto 10 
      if(slg(i).ne.void) goto 10
      if(cTg(i).ne.cTp(i)) then
        write(6,620) i,cTg(i),cTp(i)
 620    format(i6,2(2x,a12),' cTs do not match.')
        stop
      end if 
      im1=i-1
      ip1=i+1
      if(slg(im1).eq.void .or. slg(ip1).eq.void) goto 10
      slpd=slp(ip1)-slp(im1)
      if(slpd.ne.0.) then
        r=(slp(i)-slp(im1))/slpd
        slg(i)=r*slg(ip1)+(1.-r)*slg(im1)
      else
        slg(i)=(slg(ip1)+slp(im1))*0.5
      end if
      cI(i)='T'
  10  continue

      open (3,file=fnf,status='unknown')
      do i=1,ng
        if(cI(i).eq.'T') then
          isl=nint(slg(i)*1000.)
          write(csl,'(i6)') isl
          do l=1,6
            if(csl(l:l).ne.' ') goto 20
          end do
  20      csl=csl(l:6)
c         write(6,*) csl,l
          write(3,210) trim(sid),cTg(i),cTg(i),'T',trim(csl)
 210      format(a,',',a12,',',a12,',',a1,',',a)
        end if
      end do
      close(3)

      stop
      end
