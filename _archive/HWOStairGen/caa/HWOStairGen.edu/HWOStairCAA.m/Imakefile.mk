# HWOStairCAA.m — Imakefile.mk (v01)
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
  CATMathematics
# [E] JS0GROUP/JS0FM (System) and DI0PANV2 (Dialog) : verify names in RADE (same note as v05.1)
