#======================================================================
# Imakefile for module HWOStairCAA.m  (v02-R2026x build)
#   - Planner / RefGeom (former HWOStairCore.m) are compiled in this module
#   - SDD navigation / update are own code (HWOStairSddNav.cpp), no CAADoc sample module
#   Module names taken from CAAStructureDetDesign.edu Imakefiles (R2026x) and the HWOCAA framework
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
