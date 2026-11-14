# HWOSrlCAA.m — Imakefile.mk (OUT-223 v01). Module names from refman "include the module" [C] unless marked.
BUILT_OBJECT_TYPE = SHARED LIBRARY
LINK_WITH = \
  JS0GROUP JS0FM            \
  HWOSrlCore                \
  CATPipeTubeDesignUseItf   \
  CATAfrFoundation          \
  CATAfrItf                 \
  CATDialogEngine           \
  DI0PANV2
# [E] verify in RADE: DI0PANV2 = Dialog module, CATPipeTubeDesignUseItf module name (refman page footer of CATPipSessionServicesProvider)
