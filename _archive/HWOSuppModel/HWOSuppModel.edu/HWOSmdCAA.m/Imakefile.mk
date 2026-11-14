# HWOSmdCAA.m — Imakefile.mk (OUT-224 v01). Module names from refman "include the module" [C] unless marked.
BUILT_OBJECT_TYPE = SHARED LIBRARY
LINK_WITH = \
  JS0GROUP JS0FM HWOSrlCore HWOSmdCore \
  CATPipeTubeDesignUseItf CATStrUseItf CATGSMUseItf CATMecModUseItf CATMecModLiveUseItf \
  KnowledgeItf CATPLMComponentInterfaces CATProductStructureUseItf CATPLMUpdateUseItf \
  DataCommonProtocolUse ObjectModelerSystem CATAfrFoundation CATAfrItf CATVisItf CATDialogEngine DI0PANV2 CATMathematics \
  $(HWO_CAASDD_SAMPLES_MODULE)
# HWO_CAASDD_SAMPLES_MODULE = module of CAAStructureDetDesign.edu that holds CAASddNavigationServices / CAASddModelServices  [E] (HWOStairGen D2)
#   or compile with -DHWO_NO_CAASDD_SAMPLES and replace HWOSmdSddNav.cpp with own navigation code.
# [E] verify in RADE: KnowledgeItf, CATPLMModelerBaseInterfaces (CATIMovable), DataCommonProtocolUse module names.
