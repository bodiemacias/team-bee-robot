#
# Generated Makefile - do not edit!
#
# Edit the Makefile in the project folder instead (../Makefile). Each target
# has a -pre and a -post target defined where you can add customized code.
#
# This makefile implements configuration specific macros and targets.


# Include project Makefile
ifeq "${IGNORE_LOCAL}" "TRUE"
# do not include local makefile. User is passing all local related variables already
else
include Makefile
# Include makefile containing local settings
ifeq "$(wildcard nbproject/Makefile-local-default.mk)" "nbproject/Makefile-local-default.mk"
include nbproject/Makefile-local-default.mk
endif
endif

# Environment
MKDIR=gnumkdir -p
RM=rm -f 
MV=mv 
CP=cp 

# Macros
CND_CONF=default
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
IMAGE_TYPE=debug
OUTPUT_SUFFIX=elf
DEBUGGABLE_SUFFIX=elf
FINAL_IMAGE=${DISTDIR}/Team_BEE.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}
else
IMAGE_TYPE=production
OUTPUT_SUFFIX=hex
DEBUGGABLE_SUFFIX=elf
FINAL_IMAGE=${DISTDIR}/Team_BEE.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}
endif

ifeq ($(COMPARE_BUILD), true)
COMPARISON_BUILD=-mafrlcsj
else
COMPARISON_BUILD=
endif

# Object Directory
OBJECTDIR=build/${CND_CONF}/${IMAGE_TYPE}

# Distribution Directory
DISTDIR=dist/${CND_CONF}/${IMAGE_TYPE}

# Source Files Quoted if spaced
SOURCEFILES_QUOTED_IF_SPACED=../../Downloads/ECE118/ECE118/src/BOARD.c ../../Downloads/ECE118/ECE118/src/ES_Framework.c ../../Downloads/ECE118/ECE118/src/IO_Ports.c ../../Downloads/ECE118/ECE118/src/pwm.c ../../Downloads/ECE118/ECE118/src/timers.c Bumperservice.c main.c EventCheckers.c ../../Downloads/ECE118/ECE118/src/ES_CheckEvents.c ../../Downloads/ECE118/ECE118/src/ES_Queue.c ../../Downloads/ECE118/ECE118/src/ES_Timers.c ../../Downloads/ECE118/ECE118/src/serial.c Tapeservice.c Distance.c EvadeSubHSM.c RobotHSM.c ShooterService.c ShootSubHSM.c EdgeSubHSM.c Motion.c Motors.c ../../Downloads/ECE118/ECE118/src/AD.c ../../Downloads/ECE118/ECE118/boxSubHSM.c ../../Downloads/ECE118/ECE118/LaserEvadeSubHSM.c ../../Downloads/ECE118/ECE118/HuntSubHSM.c

# Object Files Quoted if spaced
OBJECTFILES_QUOTED_IF_SPACED=${OBJECTDIR}/_ext/822884928/BOARD.o ${OBJECTDIR}/_ext/822884928/ES_Framework.o ${OBJECTDIR}/_ext/822884928/IO_Ports.o ${OBJECTDIR}/_ext/822884928/pwm.o ${OBJECTDIR}/_ext/822884928/timers.o ${OBJECTDIR}/Bumperservice.o ${OBJECTDIR}/main.o ${OBJECTDIR}/EventCheckers.o ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o ${OBJECTDIR}/_ext/822884928/ES_Queue.o ${OBJECTDIR}/_ext/822884928/ES_Timers.o ${OBJECTDIR}/_ext/822884928/serial.o ${OBJECTDIR}/Tapeservice.o ${OBJECTDIR}/Distance.o ${OBJECTDIR}/EvadeSubHSM.o ${OBJECTDIR}/RobotHSM.o ${OBJECTDIR}/ShooterService.o ${OBJECTDIR}/ShootSubHSM.o ${OBJECTDIR}/EdgeSubHSM.o ${OBJECTDIR}/Motion.o ${OBJECTDIR}/Motors.o ${OBJECTDIR}/_ext/822884928/AD.o ${OBJECTDIR}/_ext/99575829/boxSubHSM.o ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o
POSSIBLE_DEPFILES=${OBJECTDIR}/_ext/822884928/BOARD.o.d ${OBJECTDIR}/_ext/822884928/ES_Framework.o.d ${OBJECTDIR}/_ext/822884928/IO_Ports.o.d ${OBJECTDIR}/_ext/822884928/pwm.o.d ${OBJECTDIR}/_ext/822884928/timers.o.d ${OBJECTDIR}/Bumperservice.o.d ${OBJECTDIR}/main.o.d ${OBJECTDIR}/EventCheckers.o.d ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o.d ${OBJECTDIR}/_ext/822884928/ES_Queue.o.d ${OBJECTDIR}/_ext/822884928/ES_Timers.o.d ${OBJECTDIR}/_ext/822884928/serial.o.d ${OBJECTDIR}/Tapeservice.o.d ${OBJECTDIR}/Distance.o.d ${OBJECTDIR}/EvadeSubHSM.o.d ${OBJECTDIR}/RobotHSM.o.d ${OBJECTDIR}/ShooterService.o.d ${OBJECTDIR}/ShootSubHSM.o.d ${OBJECTDIR}/EdgeSubHSM.o.d ${OBJECTDIR}/Motion.o.d ${OBJECTDIR}/Motors.o.d ${OBJECTDIR}/_ext/822884928/AD.o.d ${OBJECTDIR}/_ext/99575829/boxSubHSM.o.d ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o.d ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o.d

# Object Files
OBJECTFILES=${OBJECTDIR}/_ext/822884928/BOARD.o ${OBJECTDIR}/_ext/822884928/ES_Framework.o ${OBJECTDIR}/_ext/822884928/IO_Ports.o ${OBJECTDIR}/_ext/822884928/pwm.o ${OBJECTDIR}/_ext/822884928/timers.o ${OBJECTDIR}/Bumperservice.o ${OBJECTDIR}/main.o ${OBJECTDIR}/EventCheckers.o ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o ${OBJECTDIR}/_ext/822884928/ES_Queue.o ${OBJECTDIR}/_ext/822884928/ES_Timers.o ${OBJECTDIR}/_ext/822884928/serial.o ${OBJECTDIR}/Tapeservice.o ${OBJECTDIR}/Distance.o ${OBJECTDIR}/EvadeSubHSM.o ${OBJECTDIR}/RobotHSM.o ${OBJECTDIR}/ShooterService.o ${OBJECTDIR}/ShootSubHSM.o ${OBJECTDIR}/EdgeSubHSM.o ${OBJECTDIR}/Motion.o ${OBJECTDIR}/Motors.o ${OBJECTDIR}/_ext/822884928/AD.o ${OBJECTDIR}/_ext/99575829/boxSubHSM.o ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o

# Source Files
SOURCEFILES=../../Downloads/ECE118/ECE118/src/BOARD.c ../../Downloads/ECE118/ECE118/src/ES_Framework.c ../../Downloads/ECE118/ECE118/src/IO_Ports.c ../../Downloads/ECE118/ECE118/src/pwm.c ../../Downloads/ECE118/ECE118/src/timers.c Bumperservice.c main.c EventCheckers.c ../../Downloads/ECE118/ECE118/src/ES_CheckEvents.c ../../Downloads/ECE118/ECE118/src/ES_Queue.c ../../Downloads/ECE118/ECE118/src/ES_Timers.c ../../Downloads/ECE118/ECE118/src/serial.c Tapeservice.c Distance.c EvadeSubHSM.c RobotHSM.c ShooterService.c ShootSubHSM.c EdgeSubHSM.c Motion.c Motors.c ../../Downloads/ECE118/ECE118/src/AD.c ../../Downloads/ECE118/ECE118/boxSubHSM.c ../../Downloads/ECE118/ECE118/LaserEvadeSubHSM.c ../../Downloads/ECE118/ECE118/HuntSubHSM.c



CFLAGS=
ASFLAGS=
LDLIBSOPTIONS=

############# Tool locations ##########################################
# If you copy a project from one host to another, the path where the  #
# compiler is installed may be different.                             #
# If you open this project with MPLAB X in the new host, this         #
# makefile will be regenerated and the paths will be corrected.       #
#######################################################################
# fixDeps replaces a bunch of sed/cat/printf statements that slow down the build
FIXDEPS=fixDeps

.build-conf:  ${BUILD_SUBPROJECTS}
ifneq ($(INFORMATION_MESSAGE), )
	@echo $(INFORMATION_MESSAGE)
endif
	${MAKE}  -f nbproject/Makefile-default.mk ${DISTDIR}/Team_BEE.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}

MP_PROCESSOR_OPTION=32MX320F128H
MP_LINKER_FILE_OPTION=,--script="..\..\Downloads\ECE118\ECE118\bootloader320.ld"
# ------------------------------------------------------------------------------------
# Rules for buildStep: assemble
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
else
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: assembleWithPreprocess
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
else
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: compile
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
${OBJECTDIR}/_ext/822884928/BOARD.o: ../../Downloads/ECE118/ECE118/src/BOARD.c  .generated_files/flags/default/7e342c04855da8f5c9ae33cfed20bca3a9986a9a .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/BOARD.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/BOARD.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/BOARD.o.d" -o ${OBJECTDIR}/_ext/822884928/BOARD.o ../../Downloads/ECE118/ECE118/src/BOARD.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/ES_Framework.o: ../../Downloads/ECE118/ECE118/src/ES_Framework.c  .generated_files/flags/default/7a16015e464958e3dc3db67f85c4a797694dc652 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Framework.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Framework.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/ES_Framework.o.d" -o ${OBJECTDIR}/_ext/822884928/ES_Framework.o ../../Downloads/ECE118/ECE118/src/ES_Framework.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/IO_Ports.o: ../../Downloads/ECE118/ECE118/src/IO_Ports.c  .generated_files/flags/default/a46f6179f598fd1417d0c985b7cc3cf115ad47b9 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/IO_Ports.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/IO_Ports.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/IO_Ports.o.d" -o ${OBJECTDIR}/_ext/822884928/IO_Ports.o ../../Downloads/ECE118/ECE118/src/IO_Ports.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/pwm.o: ../../Downloads/ECE118/ECE118/src/pwm.c  .generated_files/flags/default/f23b39a0ec3d4f22be3248fb401120c80be2a79 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/pwm.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/pwm.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/pwm.o.d" -o ${OBJECTDIR}/_ext/822884928/pwm.o ../../Downloads/ECE118/ECE118/src/pwm.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/timers.o: ../../Downloads/ECE118/ECE118/src/timers.c  .generated_files/flags/default/de1670c403fca83b3e7726dece22e7ae97083790 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/timers.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/timers.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/timers.o.d" -o ${OBJECTDIR}/_ext/822884928/timers.o ../../Downloads/ECE118/ECE118/src/timers.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Bumperservice.o: Bumperservice.c  .generated_files/flags/default/e94574f7b85e28053402cbb0f9ce27aae28ae5d2 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Bumperservice.o.d 
	@${RM} ${OBJECTDIR}/Bumperservice.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Bumperservice.o.d" -o ${OBJECTDIR}/Bumperservice.o Bumperservice.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/main.o: main.c  .generated_files/flags/default/2d0e4450be38683bcc8165e146935d3094ff0378 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/main.o.d 
	@${RM} ${OBJECTDIR}/main.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/main.o.d" -o ${OBJECTDIR}/main.o main.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/EventCheckers.o: EventCheckers.c  .generated_files/flags/default/20e718a998422da44abaeeab528d5cc907991cab .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/EventCheckers.o.d 
	@${RM} ${OBJECTDIR}/EventCheckers.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/EventCheckers.o.d" -o ${OBJECTDIR}/EventCheckers.o EventCheckers.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o: ../../Downloads/ECE118/ECE118/src/ES_CheckEvents.c  .generated_files/flags/default/998ded8453d79b89de6660b3fe50c4252bfbfc8b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o.d" -o ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o ../../Downloads/ECE118/ECE118/src/ES_CheckEvents.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/ES_Queue.o: ../../Downloads/ECE118/ECE118/src/ES_Queue.c  .generated_files/flags/default/8b092799e334af896ac5d6a9d9256d7faa6a08a7 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Queue.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Queue.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/ES_Queue.o.d" -o ${OBJECTDIR}/_ext/822884928/ES_Queue.o ../../Downloads/ECE118/ECE118/src/ES_Queue.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/ES_Timers.o: ../../Downloads/ECE118/ECE118/src/ES_Timers.c  .generated_files/flags/default/948daf061b6c50042f51e61885e060d89ad16bc2 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Timers.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Timers.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/ES_Timers.o.d" -o ${OBJECTDIR}/_ext/822884928/ES_Timers.o ../../Downloads/ECE118/ECE118/src/ES_Timers.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/serial.o: ../../Downloads/ECE118/ECE118/src/serial.c  .generated_files/flags/default/47b4c9454391b553b446f1358055e4d3756ca0e0 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/serial.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/serial.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/serial.o.d" -o ${OBJECTDIR}/_ext/822884928/serial.o ../../Downloads/ECE118/ECE118/src/serial.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Tapeservice.o: Tapeservice.c  .generated_files/flags/default/db9e3764a874211ddeef783e7284f73b280cda8b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Tapeservice.o.d 
	@${RM} ${OBJECTDIR}/Tapeservice.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Tapeservice.o.d" -o ${OBJECTDIR}/Tapeservice.o Tapeservice.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Distance.o: Distance.c  .generated_files/flags/default/a2c96db6634b44b11407324129d4314b48b37c65 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Distance.o.d 
	@${RM} ${OBJECTDIR}/Distance.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Distance.o.d" -o ${OBJECTDIR}/Distance.o Distance.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/EvadeSubHSM.o: EvadeSubHSM.c  .generated_files/flags/default/8821aa423a26cfa80e924c00284e600b6cd69312 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/EvadeSubHSM.o.d 
	@${RM} ${OBJECTDIR}/EvadeSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/EvadeSubHSM.o.d" -o ${OBJECTDIR}/EvadeSubHSM.o EvadeSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/RobotHSM.o: RobotHSM.c  .generated_files/flags/default/7ab6ee471a24064c4fa072dfd9051d473b40d8d8 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/RobotHSM.o.d 
	@${RM} ${OBJECTDIR}/RobotHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/RobotHSM.o.d" -o ${OBJECTDIR}/RobotHSM.o RobotHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/ShooterService.o: ShooterService.c  .generated_files/flags/default/c4fac5ce49a56726d690d9d426c97d6fde6ad6b0 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/ShooterService.o.d 
	@${RM} ${OBJECTDIR}/ShooterService.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/ShooterService.o.d" -o ${OBJECTDIR}/ShooterService.o ShooterService.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/ShootSubHSM.o: ShootSubHSM.c  .generated_files/flags/default/7bbae67d1d97edb500f69720abb89235187ff155 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/ShootSubHSM.o.d 
	@${RM} ${OBJECTDIR}/ShootSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/ShootSubHSM.o.d" -o ${OBJECTDIR}/ShootSubHSM.o ShootSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/EdgeSubHSM.o: EdgeSubHSM.c  .generated_files/flags/default/1af89a4c035eb4e50a7c2bf6c7f137d5fcca863b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/EdgeSubHSM.o.d 
	@${RM} ${OBJECTDIR}/EdgeSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/EdgeSubHSM.o.d" -o ${OBJECTDIR}/EdgeSubHSM.o EdgeSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Motion.o: Motion.c  .generated_files/flags/default/3cee960a263b70db53b9648c42d2492f2be3aac7 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Motion.o.d 
	@${RM} ${OBJECTDIR}/Motion.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Motion.o.d" -o ${OBJECTDIR}/Motion.o Motion.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Motors.o: Motors.c  .generated_files/flags/default/96f34e6b5d5d67c8341e149d2e11395391465d53 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Motors.o.d 
	@${RM} ${OBJECTDIR}/Motors.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Motors.o.d" -o ${OBJECTDIR}/Motors.o Motors.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/AD.o: ../../Downloads/ECE118/ECE118/src/AD.c  .generated_files/flags/default/1fb75c377ea5d06c2ac6fe7b15b782e61d94cd06 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/AD.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/AD.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/AD.o.d" -o ${OBJECTDIR}/_ext/822884928/AD.o ../../Downloads/ECE118/ECE118/src/AD.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/99575829/boxSubHSM.o: ../../Downloads/ECE118/ECE118/boxSubHSM.c  .generated_files/flags/default/7369b8b0755e979b01a25485fc1003e6fca72a13 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/99575829" 
	@${RM} ${OBJECTDIR}/_ext/99575829/boxSubHSM.o.d 
	@${RM} ${OBJECTDIR}/_ext/99575829/boxSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/99575829/boxSubHSM.o.d" -o ${OBJECTDIR}/_ext/99575829/boxSubHSM.o ../../Downloads/ECE118/ECE118/boxSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o: ../../Downloads/ECE118/ECE118/LaserEvadeSubHSM.c  .generated_files/flags/default/2b5406b068830b892011f59a761f08797b9e3536 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/99575829" 
	@${RM} ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o.d 
	@${RM} ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o.d" -o ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o ../../Downloads/ECE118/ECE118/LaserEvadeSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/99575829/HuntSubHSM.o: ../../Downloads/ECE118/ECE118/HuntSubHSM.c  .generated_files/flags/default/b99d8279257d6de6c2b8f9896ddcd314bedaaa9d .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/99575829" 
	@${RM} ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o.d 
	@${RM} ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE) -g -D__DEBUG -D__MPLAB_DEBUGGER_SIMULATOR=1  -fframe-base-loclist  -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/99575829/HuntSubHSM.o.d" -o ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o ../../Downloads/ECE118/ECE118/HuntSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
else
${OBJECTDIR}/_ext/822884928/BOARD.o: ../../Downloads/ECE118/ECE118/src/BOARD.c  .generated_files/flags/default/7cbc4aec896938cb16b51f1c1906e5b3553900ac .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/BOARD.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/BOARD.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/BOARD.o.d" -o ${OBJECTDIR}/_ext/822884928/BOARD.o ../../Downloads/ECE118/ECE118/src/BOARD.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/ES_Framework.o: ../../Downloads/ECE118/ECE118/src/ES_Framework.c  .generated_files/flags/default/1a025d98aaf85b861f46ea602d3f58c20386e052 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Framework.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Framework.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/ES_Framework.o.d" -o ${OBJECTDIR}/_ext/822884928/ES_Framework.o ../../Downloads/ECE118/ECE118/src/ES_Framework.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/IO_Ports.o: ../../Downloads/ECE118/ECE118/src/IO_Ports.c  .generated_files/flags/default/f49d82d47aeb819d781b44b046d7b4cc87fdd15f .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/IO_Ports.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/IO_Ports.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/IO_Ports.o.d" -o ${OBJECTDIR}/_ext/822884928/IO_Ports.o ../../Downloads/ECE118/ECE118/src/IO_Ports.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/pwm.o: ../../Downloads/ECE118/ECE118/src/pwm.c  .generated_files/flags/default/a39f2e9935a22790770d6b0879fce332cf4a451f .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/pwm.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/pwm.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/pwm.o.d" -o ${OBJECTDIR}/_ext/822884928/pwm.o ../../Downloads/ECE118/ECE118/src/pwm.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/timers.o: ../../Downloads/ECE118/ECE118/src/timers.c  .generated_files/flags/default/5f34e06ad7da44351304503b876c077dda7f09d8 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/timers.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/timers.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/timers.o.d" -o ${OBJECTDIR}/_ext/822884928/timers.o ../../Downloads/ECE118/ECE118/src/timers.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Bumperservice.o: Bumperservice.c  .generated_files/flags/default/3c527e74b67f685313373128ad2be9fed891fd03 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Bumperservice.o.d 
	@${RM} ${OBJECTDIR}/Bumperservice.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Bumperservice.o.d" -o ${OBJECTDIR}/Bumperservice.o Bumperservice.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/main.o: main.c  .generated_files/flags/default/8ef9f66594673ba7852e564647a95c295f115a95 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/main.o.d 
	@${RM} ${OBJECTDIR}/main.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/main.o.d" -o ${OBJECTDIR}/main.o main.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/EventCheckers.o: EventCheckers.c  .generated_files/flags/default/6d3de2812a2029a60a39d63df40a4e5f55ba377a .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/EventCheckers.o.d 
	@${RM} ${OBJECTDIR}/EventCheckers.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/EventCheckers.o.d" -o ${OBJECTDIR}/EventCheckers.o EventCheckers.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o: ../../Downloads/ECE118/ECE118/src/ES_CheckEvents.c  .generated_files/flags/default/406daf1c6953fc58add395f63ccd147e8b1eb72a .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o.d" -o ${OBJECTDIR}/_ext/822884928/ES_CheckEvents.o ../../Downloads/ECE118/ECE118/src/ES_CheckEvents.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/ES_Queue.o: ../../Downloads/ECE118/ECE118/src/ES_Queue.c  .generated_files/flags/default/3c5516fd728272a539bdd16b2fa92c5eb3ba6e7d .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Queue.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Queue.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/ES_Queue.o.d" -o ${OBJECTDIR}/_ext/822884928/ES_Queue.o ../../Downloads/ECE118/ECE118/src/ES_Queue.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/ES_Timers.o: ../../Downloads/ECE118/ECE118/src/ES_Timers.c  .generated_files/flags/default/116e24ec6d223e9a61796356ba440a95d11ef28c .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Timers.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/ES_Timers.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/ES_Timers.o.d" -o ${OBJECTDIR}/_ext/822884928/ES_Timers.o ../../Downloads/ECE118/ECE118/src/ES_Timers.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/serial.o: ../../Downloads/ECE118/ECE118/src/serial.c  .generated_files/flags/default/4341354e46d031e986a75587eece1875b2da4c25 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/serial.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/serial.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/serial.o.d" -o ${OBJECTDIR}/_ext/822884928/serial.o ../../Downloads/ECE118/ECE118/src/serial.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Tapeservice.o: Tapeservice.c  .generated_files/flags/default/12385a3abb9878cec785f0247c8aaf4c9098f6da .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Tapeservice.o.d 
	@${RM} ${OBJECTDIR}/Tapeservice.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Tapeservice.o.d" -o ${OBJECTDIR}/Tapeservice.o Tapeservice.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Distance.o: Distance.c  .generated_files/flags/default/f4a3ebd2434ce35c46fdecfafe2808547ad0907c .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Distance.o.d 
	@${RM} ${OBJECTDIR}/Distance.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Distance.o.d" -o ${OBJECTDIR}/Distance.o Distance.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/EvadeSubHSM.o: EvadeSubHSM.c  .generated_files/flags/default/cc0f462883ec96fdfa4c7be93b4bccc17abdf94e .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/EvadeSubHSM.o.d 
	@${RM} ${OBJECTDIR}/EvadeSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/EvadeSubHSM.o.d" -o ${OBJECTDIR}/EvadeSubHSM.o EvadeSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/RobotHSM.o: RobotHSM.c  .generated_files/flags/default/b63573412143bfd19ad3feb8789b6914326d2583 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/RobotHSM.o.d 
	@${RM} ${OBJECTDIR}/RobotHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/RobotHSM.o.d" -o ${OBJECTDIR}/RobotHSM.o RobotHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/ShooterService.o: ShooterService.c  .generated_files/flags/default/c4bffa39b9793ee2c0683a53d9cc48f977fe7ea1 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/ShooterService.o.d 
	@${RM} ${OBJECTDIR}/ShooterService.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/ShooterService.o.d" -o ${OBJECTDIR}/ShooterService.o ShooterService.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/ShootSubHSM.o: ShootSubHSM.c  .generated_files/flags/default/d5e0cf42a3e7737b569699cb7415e718a3651e0c .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/ShootSubHSM.o.d 
	@${RM} ${OBJECTDIR}/ShootSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/ShootSubHSM.o.d" -o ${OBJECTDIR}/ShootSubHSM.o ShootSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/EdgeSubHSM.o: EdgeSubHSM.c  .generated_files/flags/default/1a566a8976d85df22eed40d819bd9541e595aa51 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/EdgeSubHSM.o.d 
	@${RM} ${OBJECTDIR}/EdgeSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/EdgeSubHSM.o.d" -o ${OBJECTDIR}/EdgeSubHSM.o EdgeSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Motion.o: Motion.c  .generated_files/flags/default/e7ba2ce47b2c79907d7df0036bf94911011cf163 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Motion.o.d 
	@${RM} ${OBJECTDIR}/Motion.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Motion.o.d" -o ${OBJECTDIR}/Motion.o Motion.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/Motors.o: Motors.c  .generated_files/flags/default/bb3e907e391ed18a4b55c6550ffa5e82e89aadda .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Motors.o.d 
	@${RM} ${OBJECTDIR}/Motors.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/Motors.o.d" -o ${OBJECTDIR}/Motors.o Motors.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/822884928/AD.o: ../../Downloads/ECE118/ECE118/src/AD.c  .generated_files/flags/default/b2c469b1b6bd549e8a67edcafb1c3784c60a9f94 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/822884928" 
	@${RM} ${OBJECTDIR}/_ext/822884928/AD.o.d 
	@${RM} ${OBJECTDIR}/_ext/822884928/AD.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/822884928/AD.o.d" -o ${OBJECTDIR}/_ext/822884928/AD.o ../../Downloads/ECE118/ECE118/src/AD.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/99575829/boxSubHSM.o: ../../Downloads/ECE118/ECE118/boxSubHSM.c  .generated_files/flags/default/7cff61b5e33d85e712ed7716da4899416a9645a2 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/99575829" 
	@${RM} ${OBJECTDIR}/_ext/99575829/boxSubHSM.o.d 
	@${RM} ${OBJECTDIR}/_ext/99575829/boxSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/99575829/boxSubHSM.o.d" -o ${OBJECTDIR}/_ext/99575829/boxSubHSM.o ../../Downloads/ECE118/ECE118/boxSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o: ../../Downloads/ECE118/ECE118/LaserEvadeSubHSM.c  .generated_files/flags/default/89b68edf7cce1fe480d3a7e3128ae61680e73918 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/99575829" 
	@${RM} ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o.d 
	@${RM} ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o.d" -o ${OBJECTDIR}/_ext/99575829/LaserEvadeSubHSM.o ../../Downloads/ECE118/ECE118/LaserEvadeSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
${OBJECTDIR}/_ext/99575829/HuntSubHSM.o: ../../Downloads/ECE118/ECE118/HuntSubHSM.c  .generated_files/flags/default/ac0154601c691477eb1b7321162b2b93b6f08a11 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/_ext/99575829" 
	@${RM} ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o.d 
	@${RM} ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o 
	${MP_CC}  $(MP_EXTRA_CC_PRE)  -g -x c -c -mprocessor=$(MP_PROCESSOR_OPTION)  -ffunction-sections -fdata-sections -O1 -fno-common -I"C:/Users/bodie/MPLABXProjects/Team BEE.X" -I"C:/Users/bodie/Downloads/ECE118/ECE118/src" -I"C:/Users/bodie/Downloads/ECE118/ECE118/include" -I"../../Downloads/ECE118/ECE118" -MP -MMD -MF "${OBJECTDIR}/_ext/99575829/HuntSubHSM.o.d" -o ${OBJECTDIR}/_ext/99575829/HuntSubHSM.o ../../Downloads/ECE118/ECE118/HuntSubHSM.c    -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -mdfp="${DFP_DIR}"  
	
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: compileCPP
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
else
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: link
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
${DISTDIR}/Team_BEE.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}: ${OBJECTFILES}  nbproject/Makefile-${CND_CONF}.mk    ../../Downloads/ECE118/ECE118/bootloader320.ld
	@${MKDIR} ${DISTDIR} 
	${MP_CC} $(MP_EXTRA_LD_PRE) -g -mdebugger -D__MPLAB_DEBUGGER_SIMULATOR=1 -mprocessor=$(MP_PROCESSOR_OPTION)  -o ${DISTDIR}/Team_BEE.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX} ${OBJECTFILES_QUOTED_IF_SPACED}          -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)      -Wl,--defsym=__MPLAB_BUILD=1$(MP_EXTRA_LD_POST)$(MP_LINKER_FILE_OPTION),--defsym=__MPLAB_DEBUG=1,--defsym=__DEBUG=1,-D=__DEBUG_D,--defsym=__MPLAB_DEBUGGER_SIMULATOR=1,--defsym=_min_heap_size=0,--gc-sections,--no-code-in-dinit,--no-dinit-in-serial-mem,-Map="${DISTDIR}/${PROJECTNAME}.${IMAGE_TYPE}.map",--memorysummary,${DISTDIR}/memoryfile.xml -mdfp="${DFP_DIR}"
	
else
${DISTDIR}/Team_BEE.X.${IMAGE_TYPE}.${OUTPUT_SUFFIX}: ${OBJECTFILES}  nbproject/Makefile-${CND_CONF}.mk   ../../Downloads/ECE118/ECE118/bootloader320.ld
	@${MKDIR} ${DISTDIR} 
	${MP_CC} $(MP_EXTRA_LD_PRE)  -mprocessor=$(MP_PROCESSOR_OPTION)  -o ${DISTDIR}/Team_BEE.X.${IMAGE_TYPE}.${DEBUGGABLE_SUFFIX} ${OBJECTFILES_QUOTED_IF_SPACED}          -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -Wl,--defsym=__MPLAB_BUILD=1$(MP_EXTRA_LD_POST)$(MP_LINKER_FILE_OPTION),--defsym=_min_heap_size=0,--gc-sections,--no-code-in-dinit,--no-dinit-in-serial-mem,-Map="${DISTDIR}/${PROJECTNAME}.${IMAGE_TYPE}.map",--memorysummary,${DISTDIR}/memoryfile.xml -mdfp="${DFP_DIR}"
	${MP_CC_DIR}\\xc32-bin2hex ${DISTDIR}/Team_BEE.X.${IMAGE_TYPE}.${DEBUGGABLE_SUFFIX} 
endif


# Subprojects
.build-subprojects:


# Subprojects
.clean-subprojects:

# Clean Targets
.clean-conf: ${CLEAN_SUBPROJECTS}
	${RM} -r ${OBJECTDIR}
	${RM} -r ${DISTDIR}

# Enable dependency checking
.dep.inc: .depcheck-impl

DEPFILES=$(wildcard ${POSSIBLE_DEPFILES})
ifneq (${DEPFILES},)
include ${DEPFILES}
endif
