      Program hc2tide
!  2023.02.22: add the Usage statement.
      parameter (MK=160)
      character*12 cDate0,cDate1
      character*80 hcFn,outFn,str,rmCom
      character*5 KON
      COMMON /ARGUMENT/ NARG
      COMMON /BLKHCD/ aLon,aLat,HC(MK,2),nk
      COMMON /BLKAST/ KON(MK),SIG(MK),AST(MK),FAC(MK)

      NARG=IARGC()
! NARG=0 write the prompts, != 0 don't write the prompts

      if(NARG.ne.0) goto 710
      write(6,605)
 605  format(
     +  '-------------------------------------------------------------'
     +  /' Usage: hc2tide < ###.inp',
     +  /'    ###.inp file contains as :')
*     hcFn='/home/linsf/OceanLin/Tide/HC2Tide/Prog/hc2tide.inp'
      hcFn='/home/linsf/Tide/Programs/hc2tide.inp'
      open (1,file=hcFn,status='old')
  10  read (1,'(a)',end=905) str
      write(6,'(a)') trim(str)
      goto 10
 905  close(1)
      write(6,'(a)')
     +  '-------------------------------------------------------------'

 710  read (*,*,err=910) aLon, aLat     ! Longitude, Latitude
      read (*,'(a)') str                ! hc filename
      hcFn=rmCom(str)
      read (*,'(a)') cDate0             ! Begin Time
      read (*,*,err=910) itMin          ! Time interval (in minute)
      read (*,'(a)') cDate1             ! Ending Time
      read (*,'(a)') str                ! output filename
      outFn=rmCom(str)

      call gHC(hcFn)

      if(NARG.eq.0) write(6,'(2x,a,a)') 'Output Filename: ', trim(outFn)
      open (2,file=outFn,status='unknown')
      call TM_dif(cDate1,cDate0,lenMin)
      Sec=0.0
      do i = 0, lenMin, itMin
        call TM_add(cDate0,cDate1,i)
        call gAST(cDate1,Sec,HourAST)
        call HC2e(HC,nk,HourAST,E)
        write(2,210) cDate1,E
 210    format(a12,f8.3)
      end do
 910  stop
      end

      include '/home/linsf/OceanLin/Routine/TM.sub'
      include '/home/linsf/OceanLin/Common/Fortran/rmCom.fun'
      include './Sub.HC/gHC.sub'
      include './Sub.HC/gAST.sub'
      include './Sub.HC/HC2e.sub'
      include './Sub.HC/gASTRO.sub'
      include './Sub.HC/ASTRO.sub'
      include './Sub.HC/astr.sub'
