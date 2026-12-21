# StoryBoard ER88 빌드 백업 (2026-10-02)

- build_sb.py : V1 4장 기본형 생성 (88 UC)
- build_v2.py : V2 상세형 생성 — `python3 build_v2.py OUT-xxx ...`
- items.py    : UC별 Fit/Gap 항목 (공통 25 / 선실 I_ACC 8 / 철의장 I_STL 9 / 전장 I_ELE 17)
- imgs.py     : (UC, 항목 index) → 매뉴얼 이미지, 캡션, closest 여부
- htmmap.json : 매뉴얼 htm → App Map 폴더
- alltopics.txt : 스캔한 structure.xml 목차 (app / title / href)

진행 현황: 공통·선실·철의장·전장 V2 완료 (59개) + 배관 V2 완료 (29개, 2026-10-02) → ER88 전체 V2 완료.
- 배관: items_pip.py / imgs_pip.py / build_pip.py (`python3 build_pip.py [OUT-xxx ...]`)
경로 참고: 원본 Spec = OUTPUT\HWO_Outfitting_UseCase_Specification_ER_Remaining88_v1_KR_EN.xlsx,
템플릿 = OUTPUT\STORYBOARD_STEP\..._OUT-184_..._V4.pptx, 매뉴얼 = D:\Program\Korean
