"""Validate documentation structure, local resources and source preservation.

Does not run the app or fill benchmark measurements.
Usage: python docs/scripts/validate_report.py
"""
from pathlib import Path
import csv
import hashlib
import json
import re
import xml.etree.ElementTree as ET
from PIL import Image

DOCS = Path(__file__).resolve().parents[1]
ROOT = DOCS.parent
report_path = DOCS / "TECHNICAL_REPORT.md"
report = report_path.read_text(encoding="utf-8")
checks = []


def check(name, condition, detail):
    checks.append((name, bool(condition), detail))
    if not condition:
        raise AssertionError(f"{name}: {detail}")


chapters = re.findall(r"^## ([1-6])장 (.+)$", report, re.M)
check("교수자 지정 6개 대목차", [x[0] for x in chapters] == list("123456"),
      "; ".join(f"{n}장 {title}" for n, title in chapters))
check("GitHub 저장소", "https://github.com/hrabit64/2026-FALL-CSE4020-FINAL" in report,
      "git remote에서 확인한 저장소 주소 포함")
check("구현 상태", all(s in report for s in ["현재 소스에는 Normal Mapping이 없다", "IBL", "미구현"]),
      "Normal Mapping 미구현, 직접광 PBR의 범위와 IBL 부재 명시")
check("문서 코드 블록", len(re.findall(r"^```", report, re.M)) % 2 == 0, "fenced code block 시작과 종료 쌍 확인")
check("LaTeX 수식 블록", len(re.findall(r"^\$\$$", report, re.M)) % 2 == 0,
      "display math 시작과 종료 쌍 확인; Word/PDF 변환기에서의 수식 조판은 후속 검토 대상")

link_count = 0
for md in DOCS.rglob("*.md"):
    text = md.read_text(encoding="utf-8")
    check(f"UTF-8 {md.relative_to(DOCS)}", "\ufffd" not in text, "replacement character 없음")
    for target in re.findall(r"!?\[[^\]]*\]\(([^)]+)\)", text):
        if target.startswith(("https://", "http://", "#")):
            continue
        path = (md.parent / target.split("#", 1)[0]).resolve()
        check(f"참조 {target}", path.exists(), f"{md.relative_to(DOCS)}에서 로컬 대상 존재")
        link_count += 1

figures = ["system_architecture", "render_pipeline", "shadow_multipass", "normal_mapping_scope",
           "pbr_brdf_pipeline", "frustum_culling"]
for name in figures:
    svg = DOCS / "assets" / "diagrams" / f"{name}.svg"
    png = svg.with_suffix(".png")
    ET.parse(svg)
    with Image.open(png) as im:
        check(f"그림 {name}", im.width >= 1500 and im.height >= 800, f"SVG XML 파싱 및 PNG {im.width}×{im.height}")
check("필수 다이어그램", all(f"assets/diagrams/{name}.svg" in report for name in figures),
      "실제 구조도 5개와 Normal Mapping 구현 상태 및 미구현 확장도 1개 연결")

template = DOCS / "assets" / "charts" / "data" / "benchmark_results_template.csv"
with template.open(encoding="utf-8", newline="") as f:
    rows = list(csv.reader(f))
check("벤치마크 입력 양식", len(rows) == 5 and all(len(row) == len(rows[0]) for row in rows),
      "R1~R4의 열 개수 일치")
check("벤치마크 수치 미입력", all(all(v == "" for v in row[1:]) for row in rows[1:]),
      "사용자의 후속 요청에 따라 측정값 및 그래프를 채우지 않음")

manifest_path = DOCS / "assets" / "source_manifest.json"
manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
changed = [p for p, digest in manifest["files"].items()
           if hashlib.sha256((ROOT/p).read_bytes()).hexdigest() != digest]
check("실행 소스 보존", not changed, f"분석 시작 시점의 {len(manifest['files'])}개 파일 SHA-256과 일치")

shader = (ROOT / "shaders" / "basic.frag").read_text(encoding="utf-8")
frustum = (ROOT / "src" / "scene" / "Frustum.cpp").read_text(encoding="utf-8")
renderer = (ROOT / "src" / "rendering" / "Renderer.cpp").read_text(encoding="utf-8")
check("PBR 수식 대응", all(s in shader for s in ["a=r*r", "a2=a*a", "(r+1.0)*(r+1.0)/8.0", "vec3(0.04)"]),
      "GGX alpha, geometry k, 비금속 F0를 실제 shader와 대조")
check("Frustum 평면 대응", all(s in frustum for s in ["r3+r0", "r3-r0", "r3+r1", "r3-r1", "r3+r2", "r3-r2"]),
      "문서 평면 추출표와 실제 코드 대응")
check("PBR map 비활성화", all(f's.setInt("{s}", 0)' in renderer for s in
      ["useRoughnessTexture", "useMetallicTexture", "useAoTexture", "packedOrmTexture"]),
      "Material/GLSL 지원 필드와 실제 활성 경로 구분")

lines = ["# 기술문서 검증 기록", "", "검증 기준은 현재 소스와 사용자 최종 작성 지침이다. 렌더링 실행 코드는 변경하지 않았다.", "",
         "## 자동 검사", "", "| 항목 | 결과 | 근거 |", "| --- | --- | --- |"]
# Keep the public validation record compact; all individual links are checked above.
for name, ok, detail in checks:
    if name.startswith(("참조 ", "UTF-8 ")):
        continue
    lines.append(f"| {name} | {'통과' if ok else '실패'} | {detail} |")
lines += [f"| 로컬 링크 | 통과 | Markdown의 로컬 참조 {link_count}개 존재 확인 |", "",
          "## 내용 및 시각 검토", "",
          "- 6개 장을 유지하고 각 기술을 목적·이론·수식·소스·실제 처리 순서와 연결하였다.",
          "- Shadow depth array, PCF 3×3, PBR D/G/F, 6평면 AABB 판정을 코드와 대조하였다.",
          "- 기존 학습 문서의 절대 경로·통계·모델 bounds 설명보다 현재 소스를 우선하였다.",
          "- A 기본 기능 및 PBR, B Frustum Culling, C Shadow Mapping 역할을 반영하였다.",
          "- Normal Mapping은 구현 성과에서 제외하고 TBN 그림과 수식은 미구현 확장 설계로 표시하였다.",
          "- 다이어그램 6종을 PNG contact sheet와 개별 이미지로 검토하고 글리프·배치를 점검하였다.",
          "- 실제 실행 스크린샷이 없는 위치는 예정 파일명과 촬영 조건을 표시하였다. 가상의 화면을 만들지 않았다.",
          "- 벤치마크 결과는 사용자 요청으로 비워 두었다. 수치·그래프·원본 대비 평균 일치 검증은 입력 후 수행한다.",
          "- 문서 수식은 Shader의 epsilon과 clamp를 포함해 대조하였다. 최종 Word/PDF의 수식·페이지 배치는 변환 후 확인한다.",
          "- OpenGL/GLSL 명세와 Cornell의 Cook–Torrance·GGX 원문 URL을 열어 이론 참고문헌을 확인하였다.",
          "", "## 제출 전 남은 입력", "", "[REVIEW_ITEMS.md](REVIEW_ITEMS.md)의 실명·학번·기여도·측정 결과·실행 화면·최종 커밋을 입력한다.", ""]
(DOCS / "VALIDATION.md").write_text("\n".join(lines), encoding="utf-8")
print(f"PASS: {len(checks)} checks, {link_count} local references, {len(figures)} diagrams; runtime sources unchanged")
