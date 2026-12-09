#======================================================================
# Imakefile for module HWOMidshipCAA.m (v02-R2026x)
#   - midship core (former HWOMidshipCore.m, pure C++14: demo core port, planner, side files) + command / dialog / SFD builder in one DLL
#     (a separate core DLL has no export declarations -> link failure; same fix as HWOStairGen / HWOSchemeImport v02)
#   - LINK_WITH = HWOSchemeCAA.m v02.3 list (built on R2026x 2026-12-08), CATSketcherUseItf for contour sketches (HWOOcxCAA.m v05)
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

# Korean UTF-8 literals (MSVC /utf-8, sources carry a BOM); DS headers: C4828 off; windows.h min/max off
LOCAL_CCFLAGS = /utf-8 /wd4828 /DNOMINMAX
