#======================================================================
# Imakefile for module HWOOcxCAA.m (v02-R2026x)
#   - OCX reader / checks / plan (pure C++) + OCX Check + OCX -> SFD Plates commands
#   - LINK_WITH = HWOStairCAA.m list (built on R2026x 2026-12-03): the SFD bridge is the same code
#======================================================================
BUILT_OBJECT_TYPE = SHARED LIBRARY

LINK_WITH = \
  JS0GROUP JS0FM JS0CORBA CATSysTS     \
  CATMathematics                       \
  CATAfrFoundation CATAfrItf           \
  CATDialogEngine DI0PANV2             \
  CATVisItf                            \
  CATStrUseItfCPP                      \
  CATGSMUseItf CAT3DPhysicalRepItf     \
  CATSketcherUseItf                    \
  CATMecModUseItf CATMecModLiveUseItf  \
  CATMmrAutomationInterfaces           \
  CATGMModelInterfaces                 \
  CATLifSpecs                          \
  DataCommonProtocolUse                \
  AD0XXBAS CATOmbLifeCycle CATOMY      \
  CATPLMComponentInterfaces            \
  CATPLMIdentificationAccess           \
  CATPLMIntegrationAccess              \
  CATPLMIntegrationUse                 \
  CATPLMUpdateUseItfCPP                \
  PLMDictionaryNavServices             \
  PLMPSISessionInterfaces              \
  ProductStructureClientIDLItf         \
  CATProductStructureInterfaces

# Korean UTF-8 message literals (MSVC /utf-8, sources carry a BOM); DS headers: C4828 off; windows.h min/max off
LOCAL_CCFLAGS = /utf-8 /wd4828 /DNOMINMAX
