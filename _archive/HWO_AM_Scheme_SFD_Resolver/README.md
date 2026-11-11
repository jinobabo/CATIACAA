# HWO AM Hull Scheme → SFD Resolver v01 (데모용)

- `scheme_parse.py` : .sch 문장 읽기 (Scheme Reader v01)
- `tables.json` : FR / LP 위치표 (DR_02.GenTab_FR.xlsx, DR_02.GenTab_LP.xlsx · PROJ 5485)
- `resolve.py` : FR·LP 기호 → mm, 패널 경계·Seam·Plate·보강재·Flange·Opening 계산 → geo.json
  `python resolve.py <Scheme 폴더> geo.json`
- `page.py` + `app.js` + `base.css` : CATIA 화면 데모 HTML 생성 `python page.py out.html`

생성: 232-TT1A(확정 좌표), 232-GR0A(232-000 = Z0 가정), 222-FR70C·FR71C(222-TT1A = Z3000 가정), 222-TT1A(232-TT1A 대칭 가정, 회색 참조).
보류 9개: 선체 곡면·Longi 또는 빠진 패널(222-TT1A 원본, 222-TT1B, 222-GR12A, 232-000, 722-000) 필요.
