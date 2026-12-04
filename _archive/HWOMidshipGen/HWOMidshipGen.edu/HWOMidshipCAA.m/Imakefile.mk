# HWOMidshipCAA.m — Imakefile.mk (v01)
# Module names from refman "your Imakefile.mk should include the module: ..." (same set as HWOStairGen v02) [C]
#   CATDlgTabContainer / CATDlgTabPage / CATDlgPushButton : DI0PANV2 [C] (class pages, R2026x)
BUILT_OBJECT_TYPE = SHARED LIBRARY

LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOMidshipCore                \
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
# [E] JS0GROUP / JS0FM (System) : verify the names in RADE (same note as HWOStairGen / HWOSfdImport v05.1)
