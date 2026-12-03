"""Regenerate report figures. Does not run or modify the renderer.

Usage: python docs/scripts/build_diagrams.py
Requires matplotlib and Pillow. SVG is for publication; PNG is for Word.
"""
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch
from PIL import Image, ImageOps, ImageDraw

OUT = Path(__file__).resolve().parents[1] / "assets" / "diagrams"
OUT.mkdir(parents=True, exist_ok=True)
plt.rcParams.update({"font.family": "Malgun Gothic", "axes.unicode_minus": False,
                     "svg.fonttype": "path", "font.size": 11})
NAVY, BLUE, TEAL, GRAY = "#17324D", "#E8F1FB", "#E4F4EF", "#F0F2F5"


def draw(name, title, subtitle, nodes, edges, footer):
    fig, ax = plt.subplots(figsize=(13.2, 7.6))
    fig.patch.set_facecolor("white")
    ax.set(xlim=(0, 13.2), ylim=(0, 7.6))
    ax.axis("off")
    ax.text(.25, 7.13, title, color=NAVY, fontsize=19, weight="bold")
    ax.text(.25, 6.66, subtitle, color="#526375", fontsize=10.5)
    for key, (x, y, w, h, label, kind) in nodes.items():
        color = {"cpu": BLUE, "gpu": TEAL, "future": "#FFF0DA", "data": GRAY}[kind]
        ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.07,rounding_size=.10",
                                   linewidth=1.1, edgecolor="#9BADBD", facecolor=color))
        ax.text(x+w/2, y+h/2, label.replace("−", "-"), va="center", ha="center", color=NAVY,
                fontsize=10.3, linespacing=1.65)
    for start, end, label in edges:
        a, b = nodes[start], nodes[end]
        ac, bc = (a[0]+a[2]/2, a[1]+a[3]/2), (b[0]+b[2]/2, b[1]+b[3]/2)
        if abs(ac[1]-bc[1]) < .1:
            p, q = (a[0]+a[2], ac[1]), (b[0], bc[1])
            if ac[0] > bc[0]:
                p, q = (a[0], ac[1]), (b[0]+b[2], bc[1])
        elif abs(ac[0]-bc[0]) < .1:
            p, q = (ac[0], a[1]), (bc[0], b[1]+b[3])
        else:
            p, q = (ac[0], a[1]), (bc[0], b[1]+b[3])
        ax.add_patch(FancyArrowPatch(p, q, arrowstyle="-|>", mutation_scale=13,
                                     linewidth=1.25, color="#536B82", shrinkA=5, shrinkB=5))
        if label:
            ax.text((p[0]+q[0])/2, (p[1]+q[1])/2+.12, label, ha="center", fontsize=9,
                    color="#526375", bbox={"facecolor":"white", "edgecolor":"none", "pad":1})
    ax.text(.25, .23, footer, fontsize=10, color="#526375")
    fig.savefig(OUT / f"{name}.svg", bbox_inches="tight", facecolor="white")
    fig.savefig(OUT / f"{name}.png", dpi=190, bbox_inches="tight", facecolor="white")
    plt.close(fig)


draw("system_architecture", "그림 2-1  LumiRoom 시스템 아키텍처", "파란색은 CPU 제어, 초록색은 GPU 처리, 회색은 공유 데이터와 리소스를 나타낸다.", {
    "app": (.3,4.7,3.4,1.2,"main → Application\n초기화 · 프레임 루프 · 종료","cpu"),
    "scene": (4.8,4.7,3.4,1.2,"Scene / ExhibitionBuilder\nSceneObject · Lamp · Camera","data"),
    "input": (9.3,4.7,3.4,1.2,"InputManager / ImGuiPanel\n입력 · 조명 · 렌더 설정","cpu"),
    "renderer": (.3,2.4,3.4,1.3,"Renderer\nShadow pass → Main pass\nFrustum / RenderStatistics","cpu"),
    "resource": (4.8,2.4,3.4,1.3,"Model · Material · Texture\nMesh · Shader · ShadowMap\nOBJ / MTL / 이미지 / GLSL","data"),
    "gpu": (9.3,2.4,3.4,1.3,"OpenGL 3.3 GPU\nDepth map · Phong / PBR\nglDrawElements","gpu"),
    "perf": (.3,.8,3.4,.8,"PerformancePanel / CullingBenchmark","cpu"),
}, [("app","scene","장면 구성"),("scene","input","UI 참조"),("app","renderer","render"),
    ("scene","resource","공유 참조"),("renderer","resource","조회 / 바인딩"),("resource","gpu","draw"),
    ("renderer","perf","통계 수집")], "Scene은 GPU draw를 직접 수행하지 않는다. Renderer가 Mesh::draw를 호출한다.")

draw("render_pipeline", "그림 2-2  실제 프레임 처리 순서", "Application::run → Renderer::render → ImGui render → glfwSwapBuffers 순서를 반영한다.", {
    "input": (.3,4.6,3.4,1.3,"이벤트 처리와 UI\n설정 갱신 → 카메라 입력\n프레임버퍼 크기 확인","cpu"),
    "shadow": (4.8,4.6,3.4,1.3,"Shadow pass\n활성 광원별 scene.objects\n카메라 컬링 적용 안 함","gpu"),
    "state": (9.3,4.6,3.4,1.3,"화면 FBO / viewport 복원\n화면 clear\n카메라 · 광원 uniform","cpu"),
    "cull": (9.3,2.2,3.4,1.3,"카메라 Frustum 계산\n객체 World AABB 판정\n시야 밖 객체 draw 생략","cpu"),
    "main": (4.8,2.2,3.4,1.3,"Main pass\nVertex → Rasterization\nFragment Phong / PBR","gpu"),
    "finish": (.3,2.2,3.4,1.3,"Lamp · cone · marker\nImGui → swap\n동일 프레임 통계 기록","cpu"),
}, [("input","shadow","Shadow ON"),("shadow","state","완료"),("state","cull",""),
    ("cull","main","후보만"),("main","finish","")], "Shadow OFF는 depth pass를 생략한다. 컬링 OFF는 main pass 객체 제외만 해제한다.")

draw("shadow_multipass", "그림 3-1  Shadow Mapping 다중 패스", "광원 n과 depth texture array layer n을 일치시키며, 각 광원의 가시성을 별도로 계산한다.", {
    "scene": (.3,4.6,3.4,1.3,"전체 scene.objects\nLocal vertex → Model M\n카메라 밖 가구도 포함","data"),
    "depth": (4.8,4.6,3.4,1.3,"광원 n의 P light × V light\nshadow_depth.vert\nDepth-only rendering","gpu"),
    "array": (9.3,4.6,3.4,1.3,"ShadowMap\n1024 × 1024 × 4\nDEPTH_COMPONENT24 / layer n","data"),
    "frag": (.3,2.0,3.4,1.4,"카메라 Main pass\nWorld fragment position\n같은 광원 행렬로 재투영","gpu"),
    "compare": (4.8,2.0,3.4,1.4,"Perspective divide → [0,1]\n현재 depth − bias > 저장 depth\n3 × 3 PCF 비교 평균","gpu"),
    "shade": (9.3,2.0,3.4,1.4,"광원별 직접광\nPhong 또는 PBR\n기여도 × (1 − shadow)","gpu"),
}, [("scene","depth","광원 반복"),("depth","array","최근접 깊이"),("scene","frag","별도 카메라 경로"),
    ("frag","compare",""),("array","compare","unit 1"),("compare","shade","")], "광원별 Shadow pass 뒤 화면 framebuffer와 viewport를 반드시 복원한다.")

draw("normal_mapping_scope", "그림 3-2  법선 처리와 Normal Mapping 확장 경로", "위쪽은 현재 구현이며 아래쪽은 미구현 확장 설계이다. Normal Mapping 적용 결과를 의미하지 않는다.", {
    "vn": (.3,4.6,3.4,1.3,"현재 구현\nOBJ vn / Plane vertex normal\nVertex에 position · normal · UV","data"),
    "normal": (4.8,4.6,3.4,1.3,"basic.vert\ntranspose(inverse(M))\n월드 공간 normal","gpu"),
    "lighting": (9.3,4.6,3.4,1.3,"basic.frag\n보간 normal 재정규화\nPhong / PBR / shadow bias","gpu"),
    "future1": (.3,2.0,3.4,1.4,"미구현 확장\n위치 / UV 미분으로 T · B\nTangent attribute와 TBN 구성","future"),
    "future2": (4.8,2.0,3.4,1.4,"미구현 확장\nNormal map RGB → 2RGB − 1\nTangent-space normal","future"),
    "future3": (9.3,2.0,3.4,1.4,"미구현 확장\nN world = normalize(TBN × N t)\n기존 조명식의 N 교체","future"),
}, [("vn","normal",""),("normal","lighting",""),("future1","future2","설계"),
    ("future2","future3","설계")], "현재 Vertex/GLSL에는 tangent attribute, TBN, normalMap sampler가 없다.")

draw("pbr_brdf_pipeline", "그림 3-3  Direct Lighting PBR 계산", "basic.frag의 shadingMode == 1 분기이며, IBL과 Normal Mapping은 포함하지 않는다.", {
    "params": (.3,4.6,3.4,1.3,"재질 입력\nDiffuse × tint → albedo\nScalar metallic / roughness","data"),
    "vectors": (4.8,4.6,3.4,1.3,"광원별 벡터\nN · V · L · H\n거리 감쇠 · cone · shadow","gpu"),
    "dgf": (9.3,4.6,3.4,1.3,"Microfacet BRDF\nD: GGX / G: Smith 근사\nF: Fresnel-Schlick","gpu"),
    "output": (.3,2.0,3.4,1.4,"출력\n고정 ambient + 직접광 합\npow(lighting, 1 / 2.2)","gpu"),
    "sum": (4.8,2.0,3.4,1.4,"활성 Spotlight 최대 4개\nBRDF × radiance × N·L\n× (1 − shadow) 누적","gpu"),
    "brdf": (9.3,2.0,3.4,1.4,"정반사 + 난반사\nfs = DGF / (4NV·NL)\nfd = (1−F)(1−metallic)albedo / π","gpu"),
}, [("params","vectors","linear 변환"),("vectors","dgf",""),("dgf","brdf",""),
    ("brdf","sum",""),("sum","output","")], "G는 미세면 가림이고 Shadow Mapping은 장면 기하의 차폐이다. 서로 다른 현상이다.")

draw("frustum_culling", "그림 3-4  Frustum Culling 객체 판정", "CPU에서 main pass draw 이전에 객체 전체 AABB를 검사한다.", {
    "pv": (.3,4.6,3.4,1.3,"Camera P × V\n행 벡터 r0 · r1 · r2 · r3\n6개 평면 추출 · 정규화","cpu"),
    "aabb": (4.8,4.6,3.4,1.3,"Model / Mesh Local AABB\n8개 corner에 Model M 적용\nWorld AABB 재구성","cpu"),
    "test": (9.3,4.6,3.4,1.3,"평면별 Positive vertex\nnormal 방향 최대 corner\ndot(n, v) + d 검사","cpu"),
    "draw": (.3,2.0,3.4,1.4,"후보 유지\nvisibleObjects 증가\nSubmesh별 uniform / draw","gpu"),
    "candidate": (4.8,2.0,3.4,1.4,"6개 평면 모두 통과\n화면 안일 가능성이 있음\n정확한 가시성 보장 아님","cpu"),
    "skip": (9.3,2.0,3.4,1.4,"어느 한 평면에서 음수\n객체 전체가 해당 경계 밖\nculledObjects 증가 → continue","cpu"),
}, [("pv","aabb","객체 반복"),("aabb","test",""),("test","skip","밖"),
    ("test","candidate","유지"),("candidate","draw","")], "Shadow pass, Lamp 외형, debug cone, marker에는 이 카메라 컬링을 적용하지 않는다.")

# A compact contact sheet is a review artifact, not a report figure.
thumbs = []
for path in sorted(OUT.glob("*.png")):
    im = Image.open(path).convert("RGB")
    im.thumbnail((780, 460))
    thumbs.append(ImageOps.pad(im, (800, 480), color="white"))
sheet = Image.new("RGB", (1600, 480 * ((len(thumbs)+1)//2)), "#DCE3EA")
for i, thumb in enumerate(thumbs):
    sheet.paste(thumb, ((i % 2)*800, (i // 2)*480))
sheet.save(OUT.parent / "diagram_review.png")
print(f"Generated {len(thumbs)} diagrams as SVG and PNG")
