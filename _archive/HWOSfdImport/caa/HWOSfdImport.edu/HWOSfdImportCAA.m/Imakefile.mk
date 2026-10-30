# HWOSfdImportCAA.m — Imakefile.mk (v05)
# Module names from refman "your Imakefile.mk should include the module: ..."  [C]
BUILT_OBJECT_TYPE = SHARED LIBRARY

LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOSfdImportCore              \
  CATStrUseItf                  \
  CATSrsUseItf                  \
  CATGSMUseItf                  \
  CATMecModUseItf               \
  CATMecModLiveUseItf           \
  KnowledgeItf                  \
  DataCommonProtocolUse         \
  ObjectModelerSystem           \
  CATPLMComponentInterfaces     \
  CATAfrFoundation              \
  CATAfrItf                     \
  CATVisItf                     \
  CATDialogEngine               \
  DI0PANV2                      \
  CATMathematics                \
  CATGMModelInterfaces          \
  CATGMGeometricInterfaces      \
  CATPLMModelerBaseInterfaces   \
  $(HWO_CAASDD_SAMPLES_MODULE)
# v04 (SDD): HWOSddNav.cpp uses the CAADoc sample services CAASddNavigationServices / CAASddModelServices
#   (CAADoc\CAAStructureDetDesign.edu). Set HWO_CAASDD_SAMPLES_MODULE to the module that builds them   [E]
#   or copy their sources into this module, or compile with -DHWO_NO_CAASDD_SAMPLES and write own navigation.
HWO_CAASDD_SAMPLES_MODULE =
# v03: + CATSrsUseItf (Space Reference System). v02 MAPPED macros removed (no #ifdef left).
# [E] JS0GROUP/JS0FM (System) and DI0PANV2 (Dialog: CATDlgFile/CATDlgNotify) : verify names in RADE.
# v05: + CATGMModelInterfaces (CATBody/CATFace/CATLoop/CATEdge), CATGMGeometricInterfaces (CATPlane/CATCylinder/CATEdgeCurve),
#      CATPLMModelerBaseInterfaces (CATIMovable)  — module names from refman 'include the module'  [C]
