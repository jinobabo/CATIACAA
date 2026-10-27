# StormRailCmd : Command / Dialog / Addin / Adapter
BUILT_OBJECT_TYPE = SHARED LIBRARY
# [API 확인] 아래 모듈 이름은 R2026x 기준으로 맞춘다
LINK_WITH = StormRailCore \
            JS0GROUP JS0FM \
            DI0PANV2 \
            CATDialogEngine \
            CATApplicationFrame \
            CATMathematics \
            CATGeometricObjects \
            CATObjectModelerBase \
            CATMecModUseItf \
            CATSpaceAnalysisItf
OS = Windows
LOCAL_CCFLAGS = /std:c++17 /utf-8
