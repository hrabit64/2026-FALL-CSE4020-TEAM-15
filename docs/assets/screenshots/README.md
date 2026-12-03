# 실행 화면 촬영 안내

현재 폴더에는 실행 스크린샷을 제공하지 않는다. 다음 파일은 촬영 후 추가할 예정 파일명이며, 기술보고서는 존재하지 않는 이미지 링크 대신 삽입 위치와 촬영 조건을 표시한다.

| 그림 | 예정 파일명 | 촬영 조건 |
| --- | --- | --- |
| 4-1 | `fig_4_1_exhibition.png` | 전체 가구와 천장 광원을 포함하고 mode·해상도·Shadow/Culling 상태 기록 |
| 4-2 | `fig_4_2_interaction.png` | 이동 전후와 단일/다중 광원 상태를 구분하고 조작 UI 값을 기록 |
| 4-3 | `fig_4_3_shadow_comparison.png` | 동일 시점·단일 광원·Phong, Shadow OFF/ON 비교 |
| 4-4 | `fig_4_4_pcf_comparison.png` | Shadow ON, bias 고정, radius 0과 1 또는 2.5, 같은 경계 확대 |
| 4-5 | `fig_4_5_phong_pbr.png` | 카메라·조명 고정, mode만 변경; gamma/ambient 차이도 캡션에 명시 |
| 4-6 | `fig_4_6_materials.png` | PBR, 식탁 위 네 축소 모형의 이름·metallic·roughness 표기 |

모든 사진은 실제 프로그램에서 촬영한다. Normal Mapping은 현재 미구현이므로 전후 이미지를 촬영하지 않는다. 서로 다른 형태의 네 모형 비교를 단일 변수의 통제 실험으로 설명하지 않는다. Culling 성능 그래프에 대응하는 카메라 시점도 별도 보관한다.
