# HWOSchemeCAA.m - Imakefile.mk (v01)
# Module names from refman "your Imakefile.mk should include the module: ..."  [C]  (same set as HWOSfdImportCAA.m v05.1)
BUILT_OBJECT_TYPE = SHARED LIBRARY
LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOSchemeCore                 \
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
  $(HWO_CAASDD_SAMPLES_MODULE)
# HWOSddNav.cpp (copied from HWOSfdImport v05.1) uses the CAADoc sample services CAASddNavigationServices / CAASddModelServices
#   (CAADoc\CAAStructureDetDesign.edu): set HWO_CAASDD_SAMPLES_MODULE to the module that builds them   [E]
HWO_CAASDD_SAMPLES_MODULE =
OS = Windows
LOCAL_CCFLAGS = /utf-8 /EHsc
