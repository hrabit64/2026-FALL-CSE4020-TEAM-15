# 기술문서 검증 기록

검증 기준은 현재 소스와 사용자 최종 작성 지침이다. 렌더링 실행 코드는 변경하지 않았다.

## 자동 검사

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| 교수자 지정 6개 대목차 | 통과 | 1장 프로젝트 개요; 2장 기본 기능 구현 사항; 3장 추가 기능 구현 사항; 4장 실행 및 시연 결과; 5장 팀원별 수행 업무 및 기여도; 6장 프로젝트를 통해 배운 점 및 아쉬운 점 |
| GitHub 저장소 | 통과 | git remote에서 확인한 저장소 주소 포함 |
| 구현 상태 | 통과 | Normal Mapping 미구현, 직접광 PBR의 범위와 IBL 부재 명시 |
| 문서 코드 블록 | 통과 | fenced code block 시작과 종료 쌍 확인 |
| LaTeX 수식 블록 | 통과 | display math 시작과 종료 쌍 확인; Word/PDF 변환기에서의 수식 조판은 후속 검토 대상 |
| 그림 system_architecture | 통과 | SVG XML 파싱 및 PNG 1981×1149 |
| 그림 render_pipeline | 통과 | SVG XML 파싱 및 PNG 1981×1149 |
| 그림 shadow_multipass | 통과 | SVG XML 파싱 및 PNG 1981×1149 |
| 그림 normal_mapping_scope | 통과 | SVG XML 파싱 및 PNG 1981×1149 |
| 그림 pbr_brdf_pipeline | 통과 | SVG XML 파싱 및 PNG 1981×1149 |
| 그림 frustum_culling | 통과 | SVG XML 파싱 및 PNG 1981×1149 |
| 필수 다이어그램 | 통과 | 실제 구조도 5개와 Normal Mapping 구현 상태 및 미구현 확장도 1개 연결 |
| 벤치마크 입력 양식 | 통과 | R1~R4의 열 개수 일치 |
| 벤치마크 수치 미입력 | 통과 | 사용자의 후속 요청에 따라 측정값 및 그래프를 채우지 않음 |
| 실행 소스 보존 | 통과 | 분석 시작 시점의 47개 파일 SHA-256과 일치 |
| PBR 수식 대응 | 통과 | GGX alpha, geometry k, 비금속 F0를 실제 shader와 대조 |
| Frustum 평면 대응 | 통과 | 문서 평면 추출표와 실제 코드 대응 |
| PBR map 비활성화 | 통과 | Material/GLSL 지원 필드와 실제 활성 경로 구분 |
| 로컬 링크 | 통과 | Markdown의 로컬 참조 73개 존재 확인 |

## 내용 및 시각 검토

- 6개 장을 유지하고 각 기술을 목적·이론·수식·소스·실제 처리 순서와 연결하였다.
- Shadow depth array, PCF 3×3, PBR D/G/F, 6평면 AABB 판정을 코드와 대조하였다.
- 기존 학습 문서의 절대 경로·통계·모델 bounds 설명보다 현재 소스를 우선하였다.
- A 기본 기능 및 PBR, B Frustum Culling, C Shadow Mapping 역할을 반영하였다.
- Normal Mapping은 구현 성과에서 제외하고 TBN 그림과 수식은 미구현 확장 설계로 표시하였다.
- 다이어그램 6종을 PNG contact sheet와 개별 이미지로 검토하고 글리프·배치를 점검하였다.
- 실제 실행 스크린샷이 없는 위치는 예정 파일명과 촬영 조건을 표시하였다. 가상의 화면을 만들지 않았다.
- 벤치마크 결과는 사용자 요청으로 비워 두었다. 수치·그래프·원본 대비 평균 일치 검증은 입력 후 수행한다.
- 문서 수식은 Shader의 epsilon과 clamp를 포함해 대조하였다. 최종 Word/PDF의 수식·페이지 배치는 변환 후 확인한다.
- OpenGL/GLSL 명세와 Cornell의 Cook–Torrance·GGX 원문 URL을 열어 이론 참고문헌을 확인하였다.

## 제출 전 남은 입력

[REVIEW_ITEMS.md](REVIEW_ITEMS.md)의 실명·학번·기여도·측정 결과·실행 화면·최종 커밋을 입력한다.
