# HWOSectionBuilderCAA.m — Imakefile.mk (v01)
# Module names from refman "your Imakefile.mk should include the module: ..."  [C] unless marked [E]
BUILT_OBJECT_TYPE = SHARED LIBRARY

LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOSectionCore                \
  CATSketcherUseItf             \
  KnowledgeItf                  \
  CATMecModUseItf               \
  CATMecModLiveUseItf           \
  DataCommonProtocolUse         \
  ObjectModelerSystem           \
  CATAfrFoundation              \
  CATAfrItf                     \
  CATVisItf                     \
  CATDialogEngine               \
  DI0PANV2
# [E] JS0GROUP/JS0FM (System), DI0PANV2 (Dialog): same as HWOSfdImport v05 - verify in RADE.
