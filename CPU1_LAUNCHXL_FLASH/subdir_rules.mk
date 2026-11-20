################################################################################
# Automatically-generated file. Do not edit!
################################################################################

SHELL = cmd.exe

# Each subdirectory must supply rules for building sources it contributes
build-1156596120: ../c2000.syscfg
	@echo 'Building file: "$<"'
	@echo 'Invoking: SysConfig'
	"C:/ti/sysconfig_1.27.0/sysconfig_cli.bat" -s "C:/ti/C2000Ware_26_01_00_00/.metadata/sdk.json" -d "F280013x" -p "64PM" -r "F280013x_64PM" --script "C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck/c2000.syscfg" -o "syscfg" --compiler ccs
	@echo 'Finished building: "$<"'
	@echo ' '

syscfg/board.c: build-1156596120 ../c2000.syscfg
syscfg/board.h: build-1156596120
syscfg/board.cmd.genlibs: build-1156596120
syscfg/board.opt: build-1156596120
syscfg/board.json: build-1156596120
syscfg/pinmux.csv: build-1156596120
syscfg/c2000ware_libraries.cmd.genlibs: build-1156596120
syscfg/c2000ware_libraries.opt: build-1156596120
syscfg/c2000ware_libraries.c: build-1156596120
syscfg/c2000ware_libraries.h: build-1156596120
syscfg/clocktree.h: build-1156596120
syscfg: build-1156596120

syscfg/%.obj: ./syscfg/%.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: C2000 Compiler'
	"C:/ti/ccs2041/ccs/tools/compiler/ti-cgt-c2000_22.6.3.LTS/bin/cl2000" -v28 -ml -mt --cla_support=cla2 --float_support=fpu32 --tmu_support=tmu0 -O2 --opt_for_speed=4 --fp_mode=relaxed --include_path="C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck" --include_path="C:/ti/C2000Ware_26_01_00_00" --include_path="C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck/device" --include_path="C:/ti/C2000Ware_26_01_00_00/driverlib/f280013x/driverlib/" --include_path="C:/ti/ccs2041/ccs/tools/compiler/ti-cgt-c2000_22.6.3.LTS/include" --include_path="C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck/libraries/DCL" --define=DEBUG --define=_FLASH --define=_LAUNCHXL_F2800137 --diag_suppress=10063 --diag_warning=225 --diag_wrap=off --display_error_number --gen_func_subsections=on --abi=eabi --preproc_with_compile --preproc_dependency="syscfg/$(basename $(<F)).d_raw" --include_path="C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck/CPU1_LAUNCHXL_FLASH/syscfg" --obj_directory="syscfg" $(GEN_OPTS__FLAG) "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

%.obj: ../%.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: C2000 Compiler'
	"C:/ti/ccs2041/ccs/tools/compiler/ti-cgt-c2000_22.6.3.LTS/bin/cl2000" -v28 -ml -mt --cla_support=cla2 --float_support=fpu32 --tmu_support=tmu0 -O2 --opt_for_speed=4 --fp_mode=relaxed --include_path="C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck" --include_path="C:/ti/C2000Ware_26_01_00_00" --include_path="C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck/device" --include_path="C:/ti/C2000Ware_26_01_00_00/driverlib/f280013x/driverlib/" --include_path="C:/ti/ccs2041/ccs/tools/compiler/ti-cgt-c2000_22.6.3.LTS/include" --include_path="C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck/libraries/DCL" --define=DEBUG --define=_FLASH --define=_LAUNCHXL_F2800137 --diag_suppress=10063 --diag_warning=225 --diag_wrap=off --display_error_number --gen_func_subsections=on --abi=eabi --preproc_with_compile --preproc_dependency="$(basename $(<F)).d_raw" --include_path="C:/Users/Intern 3/workspace_ccstheia/2800137_sync_buck/CPU1_LAUNCHXL_FLASH/syscfg" $(GEN_OPTS__FLAG) "$<"
	@echo 'Finished building: "$<"'
	@echo ' '


