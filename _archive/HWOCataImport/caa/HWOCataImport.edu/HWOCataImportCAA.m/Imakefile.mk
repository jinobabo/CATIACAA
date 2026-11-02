# HWOCataImportCAA.m — Imakefile.mk (v03). Module names from refman "your Imakefile.mk should include the module: ..." [C]
BUILT_OBJECT_TYPE = SHARED LIBRARY
LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOCataCore                   \
  KnowledgeItf                  \
  CATGSMUseItf                  \
  CATPartUseItf                 \
  CATMecModUseItf               \
  CATMecModLiveUseItf           \
  CATPipeTubeDesignUseItf       \
  CATPLMComponentInterfaces     \
  DataCommonProtocolUse         \
  ObjectModelerSystem           \
  CATAfrFoundation              \
  CATAfrItf                     \
  CATVisItf                     \
  CATDialogEngine               \
  DI0PANV2                      \
  CATMathematics
# [E] JS0GROUP/JS0FM (System) and DI0PANV2 (Dialog: CATDlgFile/CATDlgNotify) : verify names in RADE (same as HWOSfdImport v05).
