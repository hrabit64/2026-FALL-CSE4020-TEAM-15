# 벤치마크 표와 그래프 작성 안내

사용자 요청에 따라 성능 수치와 그래프를 비워 두었다. 빈 양식은 [benchmark_results_template.csv](data/benchmark_results_template.csv)이며 R1~R4는 입력용 행 이름이다. 각 행이 실제 어떤 파일과 시점에 해당하는지 작성자가 지정한다. 빈 셀을 0으로 바꾸거나 실제 값이 없는 막대를 만들지 않는다.

원본 `performance-results/*_summary.csv`와 `*_frames.csv`에서 같은 비교의 OFF/ON 값을 옮긴다. CPU/GPU, 해상도, shading mode, Shadow/PCF, 카메라와 광원 조건을 기술보고서 표 4-1에 기록한다. 모든 그래프에 단위와 비교 조건을 명시한다.

| 그림 | 작성할 그래프 | 원본 필드 | 권장 파일명 |
| --- | --- | --- | --- |
| 4-7 | 실험별 OFF/ON FPS 막대 | `average_fps` | `fig_4_7_fps.svg`, `.png` |
| 4-8 | 실험별 OFF/ON ms/frame 막대 | `average_frame_ms` | `fig_4_8_frame_time.svg`, `.png` |
| 4-9 | Main draw와 유지 객체 수의 분리 패널 | `average_main_draw_calls`, `average_visible_objects` | `fig_4_9_draw_objects.svg`, `.png` |
| 4-10 | OFF/ON 프레임 시간 추이 | `elapsed_ms`, `frame_ms` | `fig_4_10_frame_trace.svg`, `.png` |

평균 FPS는 프레임 수/총 초, 평균 ms는 총 초×1000/프레임 수로 계산한다. FPS 변화율은 `(ON/OFF-1)×100`, main draw 감소율은 `(1-ON/OFF)×100`이다. 각 기준값이 0이면 나눗셈을 적용하지 않는다.

`shadow_object_passes`는 실제 submesh GPU draw 수가 아니다. CPU 컬링 독립 시간은 현재 CSV에 없으며 `cpu_culling_ms`는 빈칸을 유지하고 본문에 측정하지 않았음을 표시한다. 전체 프레임 차이를 이 값으로 채우지 않는다. 프레임 trace의 elapsed는 각 모드 시작부터의 시간이며 워밍업 샘플은 원래 제외된다.

동일 조건 반복 여부가 확인된 자료만 평균·범위·오차 막대로 합친다. 새로운 실험이나 성능 향상 수치를 생성하지 않는다. 결과를 넣은 뒤 summary와 frames의 재계산값이 일치하는지 검증한다.
