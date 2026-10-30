# HWOSddImportBatch.m — Imakefile.mk (v04)  batch executable
BUILT_OBJECT_TYPE = LOAD MODULE
LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOSfdImportCore              \
  HWOSfdImportCAA               \
  CATPLMComponentInterfaces     \
  $(HWO_CAASDD_SAMPLES_MODULE)
# [E] HWOSddBuilderCAA lives in HWOSfdImportCAA.m (LocalInterfaces): move HWOSddApiBridge/HWOSddNav/HWOSddBuilderCAA
#     headers to PrivateInterfaces (or ProtectedInterfaces) so this module can include them.
# [E] HWO_CAASDD_SAMPLES_MODULE = module of CAASddGeneralServices / CAASddNavigationServices (CAAStructureDetDesign.edu)
HWO_CAASDD_SAMPLES_MODULE =
