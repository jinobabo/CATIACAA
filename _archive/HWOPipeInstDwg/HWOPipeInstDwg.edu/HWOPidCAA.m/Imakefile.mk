# HWOPidCAA.m — Imakefile.mk (v01). Module names from refman "your Imakefile.mk should include the module: ..." [C] unless marked.
BUILT_OBJECT_TYPE = SHARED LIBRARY
LINK_WITH = \
  JS0GROUP JS0FM                \
  HWOPidCore                    \
  DraftingUseItf                \
  CATDraftingGenUseItf          \
  CATAnnotationUseItf           \
  CATSketcherUseItf             \
  CATPipeTubeDesignUseItf       \
  CATSrsUseItf                  \
  KnowledgeItf                  \
  CATPLMComponentInterfaces     \
  CATProductStructureUseItf     \
  ObjectModelerSystem           \
  CATAfrFoundation              \
  CATAfrItf                     \
  CATVisItf                     \
  CATDialogEngine               \
  DI0PANV2                      \
  CATMathematics
# [E] verify in RADE: exact module names of DraftingUseItf / CATDraftingGenUseItf / CATAnnotationUseItf / CATSketcherUseItf / CATSrsUseItf
#     (refman page footer "include the module"), PLMModelerBaseInterfaces (CATIMovable), PsiRepresentation (CATIPsiRepresentationReference).
