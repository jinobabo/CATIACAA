# HWOStairCAA.m — Imakefile.mk (v02: + SDD path)
# Module names from refman "your Imakefile.mk should include the module: ..." (same set as HWOSfdImport v05.1) [C]
BUILT_OBJECT_TYPE = SHARED LIBRARY

LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOStairCore                  \
  CATStrUseItf                  \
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
  $(HWO_CAASDD_SAMPLES_MODULE)
# [E] JS0GROUP/JS0FM (System) and DI0PANV2 (Dialog) : verify names in RADE (same note as v05.1)
# v02 SDD path: HWOStairSddNav uses the CAADoc sample services CAASddNavigationServices / CAASddModelServices
#   (CAAStructureDetDesign.edu). Set HWO_CAASDD_SAMPLES_MODULE to the module that contains them [E], or copy their
#   sources into this module, or build with -DHWO_NO_CAASDD_SAMPLES and replace the 3 functions of HWOStairSddNav.cpp.
HWO_CAASDD_SAMPLES_MODULE =
