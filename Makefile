IAB='C:\Program Files (x86)\IAR Systems\Embedded Workbench 8.3\common\bin\IarBuild.exe'
PRG='C:\Program Files (x86)\Texas Instruments\SmartRF Tools\Flash Programmer\bin\SmartRFProgConsole.exe'
PRJ='CC2530DB\SafetyWaterValve.ewp'

build:
	$(IAB) $(PRJ) CoordinatorEB -log info -parallel 8

builde:
	$(IAB) $(PRJ) CoordinatorEB -log all -parallel 8

rebuild:
	$(IAB) $(PRJ) -build CoordinatorEB -log info

f: build
	$(PRG) S EP F=CC2530DB\CoordinatorEB\Exe\SafetyWaterValve.hex

fv: build
	$(PRG) S EPV F=CC2530DB\CoordinatorEB\Exe\SafetyWaterValve.hex