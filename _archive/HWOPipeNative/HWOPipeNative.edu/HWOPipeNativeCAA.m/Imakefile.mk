# HWOPipeNativeCAA.m — Imakefile.mk (v01). Module names from refman "your Imakefile.mk should include the module: ..." [C]
BUILT_OBJECT_TYPE = SHARED LIBRARY
LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOPipeNativeCore             \
  KnowledgeItf                  \
  CATGSMUseItf                  \
  CATPartUseItf                 \
  CATMecModUseItf               \
  CATMecModLiveUseItf           \
  CATPipeTubeDesignUseItf       \
  CATProductStructureUseItf     \
  CATPLMComponentInterfaces     \
  ObjectModelerSystem           \
  CATAfrFoundation              \
  CATAfrItf                     \
  CATVisItf                     \
  CATDialogEngine               \
  DI0PANV2                      \
  CATMathematics
# [E] verify in RADE: module names of ProductStructureInterfaces (CATIPLMProducts, CATIPrdIterator), PLMModelerBaseInterfaces (CATIMovable),
#     ObjectModelerBase (CATOmbLifeCycleRootsBag), JS0GROUP/JS0FM (System), DI0PANV2 (Dialog). Same as HWOCataImport v03 otherwise.
