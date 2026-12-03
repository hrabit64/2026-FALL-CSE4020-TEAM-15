# LumiRoom 프로젝트 최종 기술보고서

컴퓨터 그래픽스 과목 제출용 기술문서

| 항목 | 내용 |
| --- | --- |
| 프로젝트 | LumiRoom — 동적 조명 기반 가구 전시장 |
| 소스 분석 기준 | 2026년 12월 2일의 현재 작업 디렉터리 소스 |
| GitHub 저장소 | <https://github.com/hrabit64/2026-FALL-CSE4020-FINAL> |
| 기준 커밋 | `ebf9f900959b1880cd339e610850aaaadc65324e` 및 이후 로컬 변경 사항 |
| 작성자 및 팀 | A, B, C — 실명과 학번은 제출 전에 입력한다. |
| 실험 결과 | 사용자 작성 영역으로 남긴다. 수치와 성능 그래프는 삽입하지 않았다. |

LumiRoom은 동일한 실내 장면에 조명과 반사 모델을 적용하여 기하 변환, 표면 재질, 광원 가시성, 렌더링 효율 사이의 관계를 관찰하는 실시간 그래픽스 프로젝트이다. 현재 구현은 Phong 조명과 직접광 기반 PBR, 다중 Spotlight, Shadow Mapping과 PCF, CPU 기반 Frustum Culling을 포함한다. Normal Mapping, IBL, 유리의 투과 및 굴절은 현재 구현에 포함하지 않는다.

소스의 추적 가능성을 위해 [분석 대상 파일의 SHA-256 목록](assets/source_manifest.json)을 함께 보관한다. 기존 [렌더링 학습 문서](../local-docs/LUMIROOM_RENDERING_STUDY_GUIDE.md)는 보조 자료로 사용하며, 현재 코드와 다른 설명은 이 보고서에서 바로잡는다. 계획 문서에만 존재하는 기능은 구현 성과로 취급하지 않는다. 특히 현재 실행 경로는 실행 파일 폴더를 기준으로 리소스를 탐색하며, 모델 경계는 최종 draw 대상 submesh의 경계를 합쳐 구성한다.

## 1장 프로젝트 개요

### 1.1 개발 배경과 목적

컴퓨터 그래픽스의 렌더링 결과는 모델의 형상만으로 결정되지 않는다. 같은 표면도 법선, 광원 방향과 거리, 반사 모델, 재질의 거칠기, 그림자 유무에 따라 다르게 나타난다. LumiRoom은 이러한 차이를 한 전시장 안에서 비교하기 위해 제작하였다. 가구를 단순히 나열하는 대신, 사용자가 카메라와 조명을 조작하면서 이론의 시각적 효과를 확인하도록 구성하였다.

핵심 목적은 첫째, 모델·뷰·투영 변환과 Shader 기반 조명을 하나의 파이프라인으로 연결하는 데 있다. 둘째, Phong과 Cook–Torrance 계열 반사 모델의 차이를 재질 파라미터와 연관 지어 설명하는 데 있다. 셋째, 그림자 품질 개선에 필요한 추가 렌더링 비용과 시야 밖 객체 제거로 얻는 비용 절감의 관계를 관찰하는 데 있다.

### 1.2 전시장 시나리오와 사용자 이용 흐름

장면은 가로 X 방향 12, 깊이 Z 방향 10, 높이 Y 방향 6의 실내 공간으로 구성한다. 바닥·천장·네 벽은 하나의 Plane Mesh를 공유하며, 소파·의자·테이블·수납장 등의 OBJ 가구와 천장의 Spotlight 네 개를 배치한다. 모든 가구가 정상적으로 로딩되면 일반 SceneObject는 실내 평면 6개와 가구 20개로 총 26개이며, Lamp 네 개는 별도 컨테이너에 저장한다. 모델 로딩 실패 시 해당 가구는 추가하지 않으므로 객체 수는 달라질 수 있다.

사용자는 실행 직후 마우스로 시점을 조절하고 WASD로 이동한다. Space와 왼쪽 Shift는 각각 상승과 하강을 수행한다. ESC로 커서를 해제한 뒤 조명 제어 창에서 광원의 활성 상태·색·세기·회전·조사각을 변경하고, Phong 또는 Direct Lighting PBR을 선택한다. 빈 장면을 클릭하면 카메라 제어로 복귀한다. 성능 창에서는 Frustum Culling을 전환하거나 동일 시점의 OFF→ON 비교를 실행한다.

식탁 위에는 금속·패브릭·나무·유리 표면을 비교하기 위한 축소 가구 네 개를 배치하였다. 이 명칭은 현재 반사 파라미터의 용도를 나타낸다. 유리 항목도 출력 알파가 1인 불투명 표면이며, 실제 유리의 투과나 굴절을 재현하는 재질은 아니다.

### 1.3 주요 구현 기능

**표 1-1 주요 기능과 구현 상태**

| 구분 | 기능 | 실제 구현 범위 |
| --- | --- | --- |
| 기본 | 모델·Mesh | OBJ/MTL 파싱, 삼각형 인덱스, VAO/VBO/EBO, 모델 공유 |
| 기본 | 좌표 변환·카메라 | Model/View/Projection, FPS 이동, 마우스 시점, 이동 범위 제한 |
| 기본 | 텍스처·재질 | Diffuse texture, MTL Kd/Ks/Ns, 객체별 색 및 재질 override |
| 기본 | 조명 | Fragment 단위 Phong, 다중 광원 감쇠, 부드러운 Spotlight 경계 |
| 추가 | Shadow Mapping | Spotlight별 depth layer, depth-only pass와 main pass의 깊이 비교 |
| 추가 | PCF | 수동 3×3 비교 결과 평균, 반경 조절 |
| 추가 | PBR | 직접광 Cook–Torrance, GGX, Smith의 Schlick-GGX 근사, Fresnel-Schlick |
| 추가 | Frustum Culling | CPU의 6평면·객체 World AABB 검사, main pass draw 생략 |
| 추가 | 측정·시각화 | OFF→ON 워밍업·샘플링, CSV 내보내기, 조명 cone·marker |
| 미구현 | Normal Mapping | Tangent/TBN/normalMap 샘플링 경로가 없음 |
| 미구현 | 환경광 기반 PBR | IBL, irradiance/prefiltered map, BRDF LUT가 없음 |

### 1.4 개발 환경과 라이브러리

**표 1-2 소스와 빌드 설정에서 확인한 개발 환경**

| 항목 | 설정 또는 역할 |
| --- | --- |
| 플랫폼 | Windows x64 대상, Win32 시스템 라이브러리 연결 |
| 언어·빌드 | C11, C++17, CMake 3.20 이상; 현재 로컬 빌드 캐시는 MSVC와 Ninja 사용 |
| 그래픽스 API | OpenGL 3.3 Core Profile 요청, GLSL `#version 330 core` |
| GLFW | 헤더 버전 3.5.1; 창·context·입력 관리. 링크하는 사전 빌드 라이브러리의 별도 버전은 확정하지 않는다. |
| GLAD | OpenGL 함수 포인터 로딩, 저장소의 `glad.c` 사용 |
| GLM | 포함 헤더 버전 1.0.0; 벡터·행렬 및 변환 함수 |
| Dear ImGui | 포함 헤더 버전 1.92.4 WIP; GLFW/OpenGL3 backend 사용 |
| stb_image | 포함 헤더 버전 2.27; JPG/PNG 등 이미지 디코딩 |

환경 근거는 [CMakeLists.txt](../CMakeLists.txt), [Application.cpp](../src/core/Application.cpp), 각 라이브러리 헤더이다. 이것은 개발 설정이며, 4장의 벤치마크 실행 PC 사양을 대신하지 않는다.

### 1.5 저장소와 버전 이력

Git remote는 [2026-FALL-CSE4020-FINAL](https://github.com/hrabit64/2026-FALL-CSE4020-FINAL)이다. 로컬에서 확인되는 커밋은 2026년 12월 2일 15:52:34 KST의 `ebf9f90`, 메시지 `first commit` 한 건이며, 작성자 필드는 `unknown`으로 기록되어 있다. 이 기록만으로 개인별 구현 시기나 기여도를 확정할 수 없다.

현재 작업 디렉터리에는 성능 측정 관련 파일과 실행 경로·배포 설정 등을 포함한 미커밋 변경이 존재한다. 따라서 기준 커밋의 GitHub 화면과 이 보고서의 현재 코드가 완전히 같다고 가정하지 않는다. 제출 전 최종 코드를 커밋하고 이 절의 기준 커밋을 갱신한다. 팀원 역할은 사용자 확인 사항을 근거로 5장에 기재한다.

## 2장 기본 기능 구현 사항

### 2.1 전체 시스템 아키텍처

기능의 목적은 장면 데이터, 사용자 입력, GPU 자원과 draw 제어의 책임을 분리하는 데 있다. `Application`은 프로그램 수명과 프레임 실행을 소유하고, `Scene`은 객체와 광원을 보관한다. `Renderer`는 데이터를 읽어 렌더링 순서와 상태를 결정하며, `Mesh`와 `Texture` 등은 실제 OpenGL 자원을 관리한다.

![그림 2-1 LumiRoom 시스템 아키텍처](assets/diagrams/system_architecture.svg)

**그림 2-1 LumiRoom의 실제 클래스와 자원 관계.** [PNG 대체 이미지](assets/diagrams/system_architecture.png)를 Word 변환에 사용할 수 있다.

**표 2-1 디렉터리와 주요 클래스의 책임**

| 경로 | 클래스 또는 파일 | 책임 |
| --- | --- | --- |
| [main.cpp](../main.cpp) | 진입점 | Windows 실행 파일 폴더로 작업 경로 설정 후 Application 실행 |
| [src/core](../src/core) | Application, InputManager | GLFW/GLAD 초기화, 이벤트, 입력 상태, 프레임 루프 |
| [src/scene](../src/scene) | Scene, SceneObject, ExhibitionBuilder | 장면 구성, 가구 배치, 객체 데이터, 모델 캐시 |
| [src/scene](../src/scene) | Model, Material, Transform, Camera, Lamp, Frustum | 에셋 해석, 변환, 카메라, 광원, 시야 판정 |
| [src/rendering](../src/rendering) | Renderer, Mesh, Texture, Shader, ShadowMap | OpenGL 자원과 렌더링 패스 실행 |
| [src/rendering](../src/rendering) | RenderSettings, CullingBenchmark | 모드·통계와 성능 비교 상태 관리 |
| [src/ui](../src/ui) | ImGuiPanel, PerformancePanel | 조명·모드 제어와 측정 UI |
| [src/geometry](../src/geometry) | PlaneGeometry | 실내 공통 평면의 정점·인덱스 생성 |
| [shaders](../shaders) | basic, shadow_depth | 화면용 조명과 광원 시점 깊이용 GLSL |
| [assets](../assets) | models, textures_1k | 현재 장면에서 사용하는 모델·이미지 |
| [include](../include), [lib](../lib) | 포함 라이브러리 | 수학·입력·UI·이미지 처리 의존성 |

`SceneObject`는 Mesh 또는 Model 참조, Transform, 색과 재질 override를 가진다. `Model`은 여러 `ModelMesh`를 보관하며 각 부분은 Mesh와 Material을 가진다. 같은 OBJ는 `ExhibitionBuilder::modelCache_`에서 공유하므로 객체별 위치와 재질을 달리해도 동일한 GPU Mesh를 재사용할 수 있다. 일반 객체는 `scene.objects()`, 조명 외형과 광원 정보는 `scene.lamps()`에 분리한다.

Context 생성 후 GPU 자원을 초기화하며, 종료 시 장면과 모델 캐시·Renderer·ImGui 자원을 해제한 다음 창과 GLFW를 종료한다. GPU 자원 삭제가 유효한 context 안에서 이루어지도록 구성하였다.

### 2.2 전체 렌더링 파이프라인

렌더링은 CPU가 draw와 uniform을 준비하고 GPU가 정점 처리·래스터화·fragment 조명·깊이 검사를 수행하는 방식이다. OpenGL과 GLSL의 단계 의미는 [OpenGL 3.3 Core 명세](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)와 [GLSL 3.30 명세](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf)를 따른다. 아래 실행 순서는 [Application::run](../src/core/Application.cpp)과 [Renderer::render](../src/rendering/Renderer.cpp)의 실제 호출 순서를 반영한다.

![그림 2-2 전체 렌더링 파이프라인](assets/diagrams/render_pipeline.svg)

**그림 2-2 UI 입력부터 화면 표시와 통계 기록까지의 프레임 순서.**

1. `glfwPollEvents()`로 입력을 수집하고 ImGui 프레임을 시작한다.
2. 조명·렌더링 옵션과 성능 측정 UI를 처리하고 카메라를 갱신한다. 측정 중에는 카메라와 조명 제어를 고정한다.
3. 실제 framebuffer 크기를 읽고 높이가 양수인 경우 화면 비율을 계산하여 `Renderer::render()`를 호출한다.
4. 통계를 초기화하고, 그림자가 켜져 있으면 활성 광원별 depth pass를 수행한다.
5. 화면 framebuffer와 viewport를 복원하고 화면을 지운 뒤 카메라·광원·그림자 uniform을 설정한다.
6. 카메라 Frustum을 구성하고 객체의 World AABB를 검사하여 main pass draw 여부를 결정한다.
7. 통과한 객체의 재질과 텍스처를 설정하여 Mesh/submesh를 그린다. 이어 Lamp 외형, debug cone과 광원 marker를 그린다.
8. ImGui를 렌더링하고 `glfwSwapBuffers()`로 표시한 뒤 같은 프레임의 시간과 Renderer 통계를 수집한다.

`basic.vert`는 월드 위치·월드 법선·UV를 계산한다. GPU가 이를 fragment까지 보간하고, `basic.frag`는 텍스처·Phong/PBR·그림자를 결합한다. `GL_DEPTH_TEST`는 활성화하며 `GL_CULL_FACE`는 비활성화한다. 따라서 현재 CPU의 Frustum Culling을 GPU의 뒷면 제거(Back-face Culling)와 구별한다.

### 2.3 3D 모델 및 Mesh 처리

#### 구현 목적과 이론

가구의 형상을 정점과 삼각형으로 표현하고 동일 정점의 중복 저장을 줄이기 위해 인덱스 기반 Mesh를 사용한다. 정점 속성은 다음과 같다.

$$
\mathbf{v}_i=(\mathbf{p}_i,\mathbf{n}_i,\mathbf{u}_i),\qquad
\mathbf{p}_i,\mathbf{n}_i\in\mathbb{R}^3,\quad\mathbf{u}_i\in\mathbb{R}^2.
$$

여기서 $\mathbf{p}_i$는 로컬 위치, $\mathbf{n}_i$는 표면 법선, $\mathbf{u}_i$는 UV 좌표이다. 삼각형은 정점 배열을 참조하는 인덱스 세 개로 표현한다. 한 위치가 서로 다른 UV나 법선을 가지면 별도 정점이 필요하므로, 로더는 위치·UV·법선 인덱스 조합을 중복 제거의 키로 사용한다.

#### 실제 처리 과정과 특징

[Model::loadObj](../src/scene/Model.cpp)는 OBJ의 `v`, `vt`, `vn`, `f`, `mtllib`, `usemtl`, `o`, `g`를 해석한다. 양수 인덱스는 1부터 시작하는 OBJ 규칙을 0 기반으로 변환하고 음수 인덱스는 현재 배열 끝을 기준으로 해석한다. 다각형 face는 첫 정점을 기준으로 삼각형 fan으로 분해한다. 이 방법은 임의의 오목 다각형에 대한 일반 삼각분할을 보장하지 않으므로 정상적인 삼각형 또는 fan 분해 가능한 에셋을 전제로 한다.

UV의 V 좌표는 `1-v`로 변환한다. 법선이 없는 경우 기본 `(0,1,0)`을 사용하며, 기하 기반 법선 재생성 기능은 포함하지 않는다. 대부분의 모델은 같은 원본 위치 인덱스를 공유하는 삼각형을 연결 성분으로 분리하여 submesh를 구성한다. Office Props 관련 경로에는 과도한 분할을 피하는 예외가 있다. 따라서 SceneObject 하나가 여러 draw call을 발생시킬 수 있다.

[Mesh](../src/rendering/Mesh.cpp)는 정점을 VBO, 인덱스를 EBO에 업로드하고 VAO에 속성 위치 0·1·2를 등록한다. 핵심 호출은 다음과 같다.

```cpp
glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
```

정점은 `GL_STATIC_DRAW`로 업로드하며, 바닥과 벽은 [PlaneGeometry](../src/geometry/PlaneGeometry.cpp)의 정점 4개와 인덱스 6개를 공유한다. 각 Mesh는 로컬 위치의 최소·최대 좌표를 저장한다. Model은 최종적으로 생성한 submesh 경계의 합집합을 자신의 경계로 재구성하며, 이는 3.5절의 컬링 입력이 된다.

### 2.4 카메라와 좌표계 변환

#### 구현 목적과 핵심 수식

모델 좌표를 전시장 위치에 배치하고 사용자의 시점에서 투영하기 위해 Model·View·Projection 변환을 적용한다. 열벡터 기준으로 다음과 같다.

$$
\mathbf{p}_w=M\mathbf{p}_o,\qquad
\mathbf{p}_{clip}=PV\mathbf{p}_w,\qquad
M=TR_xR_yR_zS.
$$

$\mathbf{p}_o$는 동차 로컬 위치, $\mathbf{p}_w$는 월드 위치, $M$은 모델 행렬, $V$는 카메라 뷰 행렬, $P$는 투영 행렬이다. $T$는 이동, $R_x,R_y,R_z$는 축별 회전, $S$는 스케일이다. [Transform::modelMatrix](../src/scene/Transform.cpp)의 곱 순서상 정점에는 스케일→Z/Y/X 회전→이동 순서로 적용한다.

카메라의 정면 방향은 yaw $\psi$와 pitch $\theta$로 계산한다.

$$
\mathbf{f}=\operatorname{normalize}
\begin{pmatrix}\cos\psi\cos\theta\\\sin\theta\\\sin\psi\cos\theta\end{pmatrix},
\qquad V=\operatorname{lookAt}(\mathbf{c},\mathbf{c}+\mathbf{f},\mathbf{u}).
$$

$\mathbf{c}$는 카메라 위치, $\mathbf{f}$는 전방, $\mathbf{u}$는 카메라의 위쪽 방향이다. Pitch는 ±89°로 제한한다. [Camera::projectionMatrix](../src/scene/Camera.cpp)는 수직 FOV 60°, 실제 framebuffer의 aspect, near 0.1, far 100의 원근 투영을 사용한다.

#### 법선 변환과 입력 처리

비균일 스케일에서도 표면과 법선의 수직 관계를 유지하기 위해 [basic.vert](../shaders/basic.vert)는 역전치 행렬을 사용한다.

$$
\mathbf{n}_w=(M_{3\times3}^{-1})^T\mathbf{n}_o,\qquad
\mathbf{N}=\operatorname{normalize}(\mathbf{n}_{interpolated}).
$$

$\mathbf{n}_o$는 로컬 정점 법선, $\mathbf{n}_w$는 월드 법선, $\mathbf{N}$은 fragment 조명에 사용하는 재정규화 법선이다. 이 과정은 정점 법선의 좌표 변환이며 Normal Mapping은 아니다.

[Camera::move](../src/scene/Camera.cpp)는 수평 전방·오른쪽·월드 수직 방향의 입력을 합쳐 정규화하고 속도와 프레임 시간 $\Delta t$를 곱한다. 기본 이동 속도는 3.5이고 마우스 감도는 0.12이다. 이동 위치는 전시장 범위 `(-5.75,0.10,-4.75)`부터 `(5.75,5.85,4.75)`까지 clamp한다. 이는 방 경계 제한이며 가구와의 충돌 판정은 아니다.

원본 OBJ의 원점이 형상 중심과 다를 수 있으므로 Transform.position만으로 화면상 위치를 판단하지 않는다. 최종 위치는 항상 원본 정점에 모델 행렬을 적용한 결과이다. 실제 배치 단계는 정점을 자동 재중심화하지 않는다.

### 2.5 텍스처 및 재질 관리

#### 구현 목적과 이론

텍스처는 UV를 통해 표면 위치에 대응하는 색을 제공하고, 재질은 그 색이 광원에 반응하는 방식을 제어한다. UV 반복은 다음과 같다.

$$
\mathbf{u}'=\mathbf{u}\odot\mathbf{t},\qquad
\mathbf{C}_{sample}=\operatorname{texture}(T_d,\mathbf{u}')\odot\mathbf{C}_{tint}.
$$

$\mathbf{u}$는 원본 UV, $\mathbf{t}$는 객체의 `textureTiling`, $T_d$는 diffuse texture, $\mathbf{C}_{tint}$는 색조이고 $\odot$는 성분별 곱이다. 텍스처가 없으면 MTL Kd 등에 기반한 `objectColor`를 사용한다.

#### 구현과 데이터 전달

[Texture::load](../src/rendering/Texture.cpp)는 stb_image로 RGBA를 디코딩하여 `GL_RGBA8`로 업로드한다. Mipmap을 생성하고 minification에는 `GL_LINEAR_MIPMAP_LINEAR`, magnification에는 `GL_LINEAR`, UV 경계에는 `GL_REPEAT`를 사용한다. 캐시는 정규화된 파일 경로와 `weak_ptr`를 이용하여 동일 이미지의 중복 GPU 업로드를 줄인다.

MTL의 `Kd`, `Ks`, `Ns`, `map_Kd`는 각각 diffuse color, specular color, shininess, diffuse texture에 대응한다. [Material](../src/scene/Material.h)은 PBR용 scalar와 map 필드도 보유하지만, 현재 활성 경로는 3.4절에서 구분한다. 모델 캐시와 별개로 SceneObject에 `materialMetallic`, `materialRoughness`, `materialTint`를 두어 공유 모델을 독립적인 재질로 표현한다.

현재 Builder는 가구의 `textureTint`와 `materialTint`를 같은 배치 색으로 설정하고 Renderer는 둘을 곱한다. 따라서 텍스처가 있는 가구는 색조가 사실상 제곱되어 적용될 수 있다. 이를 단일 tint 적용과 혼동하지 않는다. PBR의 색 공간 처리는 3.4절에 기술한다.

### 2.6 Phong Lighting

#### 구현 목적과 수식

Phong 조명은 난반사와 정반사를 분리하여 표면의 입체감과 하이라이트를 표현하며, PBR 비교의 기준으로 사용한다. 월드 좌표의 fragment 위치를 $\mathbf{x}$, 카메라 위치를 $\mathbf{c}$, 광원 위치를 $\mathbf{p}_j$라 하면 다음과 같다.

$$
\mathbf{V}=\operatorname{normalize}(\mathbf{c}-\mathbf{x}),\quad
\mathbf{L}_j=\operatorname{normalize}(\mathbf{p}_j-\mathbf{x}),\quad
\mathbf{R}_j=\operatorname{reflect}(-\mathbf{L}_j,\mathbf{N}).
$$

$$
\mathbf{C}_{Phong}=0.12\mathbf{C}_d+
\sum_j\left[\mathbf{C}_d\max(\mathbf{N}\cdot\mathbf{L}_j,0)
+\mathbf{K}_s\max(\mathbf{V}\cdot\mathbf{R}_j,0)^{\max(n_s,1)}\right]
\odot\mathbf{E}_j(1-S_j).
$$

$\mathbf{C}_d$는 텍스처 또는 객체 색, $\mathbf{K}_s$는 MTL Ks, $n_s$는 Ns, $\mathbf{E}_j$는 감쇠와 Spotlight 경계를 반영한 광원색, $S_j$는 3.1·3.2절의 그림자 차폐율이다. $\mathbf{N}$은 단위 월드 법선이다.

#### Shader 대응과 결과의 특징

[basic.frag](../shaders/basic.frag)의 `shadingMode == 0` 분기는 `reflect(-lightDirection, surfaceNormal)`을 사용한다. Half vector의 지수로 정반사를 계산하는 Blinn–Phong과 구별한다. Ambient는 광원 루프 밖에서 한 번 더하고, 그림자는 각 광원의 diffuse·specular 기여에만 적용한다. 모든 광원을 꺼도 고정 ambient 때문에 표면이 완전히 검게 되지는 않는다.

Ns를 키우면 정반사 영역이 좁아지는 경험적 표현을 얻는다. 다만 금속성과 거칠기, Fresnel을 일관된 에너지 분배로 연결하기 어려우므로 심화 기능에서 PBR을 도입하였다. Phong과 PBR은 같은 `basic.frag`의 분기로 구현한다.

### 2.7 다중 광원 및 거리 감쇠

복수 조명이 실내 가구에 서로 다른 방향의 기여를 제공하도록 최대 네 Spotlight를 배열로 전달한다. [Renderer](../src/rendering/Renderer.cpp)는 `min(scene.lamps().size(),4)`를 광원 수로 설정하고, shader는 비활성 광원을 건너뛴다.

$$
d_j=\|\mathbf{p}_j-\mathbf{x}\|,\qquad
A_j=\frac{1}{k_c+k_ld_j+k_qd_j^2},\qquad
\mathbf{E}_j=\mathbf{C}_{light,j}I_jA_jq_j.
$$

$d_j$는 거리, $k_c,k_l,k_q$는 상수·선형·이차 감쇠 계수, $I_j$는 세기, $\mathbf{C}_{light,j}$는 광원 RGB, $q_j$는 Spotlight 경계 가중치이다. [SpotLight](../src/scene/Lamp.h)의 기본값은 `intensity=3`, `kc=1`, `kl=0.09`, `kq=0.032`이다. 이 감쇠는 실내 표현을 위한 경험적 모델이며 물리 단위가 정의된 순수 역제곱 법칙과 동일하지 않다.

광원별 결과를 성분별로 누적하여 색이 다른 여러 조명의 중첩을 표현한다. 광원별 그림자도 따로 곱하므로 한 광원에서 차폐된 표면이 다른 광원으로 밝아질 수 있다. 조명 수 증가에는 조명 연산뿐 아니라 활성 광원별 shadow pass 비용도 수반한다.

### 2.8 Spotlight

#### 조사 영역의 이론과 수식

Spotlight는 중심 방향에서 벗어난 각도에 따라 빛의 세기를 제한한다. 광원에서 밖으로 향하는 단위 방향을 $\mathbf{D}_j$라 하면 표면에서 광원으로 향하는 $\mathbf{L}_j$와는 방향 기준이 반대이다.

$$
c_j=\mathbf{L}_j\cdot(-\mathbf{D}_j),\qquad
q_j=\operatorname{clamp}\left(
\frac{c_j-\cos\theta_{outer}}{\max(\cos\theta_{inner}-\cos\theta_{outer},10^{-4})},0,1\right).
$$

$\theta_{inner}$는 빛이 완전히 유지되는 반각, $\theta_{outer}$는 빛이 사라지는 바깥 반각이다. 기본값은 각각 25°, 35°이다. 각도 대신 cosine을 사용하므로 fragment마다 역삼각함수를 계산하지 않는다. Inner cone 내부는 가중치 1, outer cone 외부는 0이며 그 사이는 cosine 값에 대해 선형 보간한다.

#### 장면과 UI 연결

[Lamp::syncSpotLight](../src/scene/Lamp.cpp)는 Transform.position을 광원 위치로 복사하고, 로컬 +Z 방향 `(0,0,1,0)`을 모델 행렬로 변환·정규화하여 광원 방향을 구한다. 동차 좌표 w=0이므로 이동 성분은 방향에 영향을 주지 않는다. 천장 Lamp의 초기 X축 90° 회전은 +Z를 아래쪽 -Y로 돌린다.

ImGui 회전 슬라이더를 변경하면 동기화 함수를 호출하여 외형과 조사 방향을 연결한다. Inner/outer cutoff와 광원색·세기를 Renderer가 uniform으로 전달한다. Outer cutoff는 그림자 투영 범위에도 사용하므로 조명 cone과 shadow map 영역의 방향이 일치하도록 구성하였다.

### 2.9 사용자 인터페이스 및 상호작용

UI의 목적은 렌더링 상태 변화를 동일 장면에서 확인하는 데 있다. [ImGuiPanel](../src/ui/ImGuiPanel.cpp)은 Shading mode, Shadow Mapping, Shadow bias, PCF radius, 전체 광원 ON/OFF와 개별 광원 설정을 제공한다. [PerformancePanel](../src/ui/PerformancePanel.cpp)은 컬링 전환과 비교 측정·CSV 저장을 담당한다.

커서 캡처 상태에서는 ImGui에 중립 마우스 입력을 전달하고 카메라가 입력을 사용한다. 커서가 해제되고 ImGui가 마우스·키보드를 점유하거나 항목이 활성 상태이면 카메라 입력을 막아 슬라이더 조작이 시점 이동을 일으키지 않도록 처리한다. 측정 중에는 조명 UI와 카메라를 고정하고 누적 마우스 이동량을 버린다.

현재 UI에는 가구별 재질 프리셋 선택, metallic/roughness의 실시간 슬라이더, 가구 위치 편집 기능이 없다. 재질 값과 배치는 현재 `ExhibitionBuilder::furniture[]`에 저장된 정적 설정이다. 4장의 시연 계획도 이 실제 기능 범위를 따른다.

## 3장 추가 기능 구현 사항

### 3.1 Shadow Mapping

#### 구현 목적과 그림자 생성 원리

국소 조명식만 사용하면 법선이 광원을 향하는 표면은 다른 가구에 가려져도 밝게 계산한다. Shadow Mapping은 광원에서 각 표면까지 빛이 도달하는지 판단하여 물체와 바닥의 공간적 관계를 표현한다. 카메라 시점에서 한 번 그리는 대신, 먼저 광원 시점에서 가장 가까운 깊이를 저장하고 화면 렌더링에서 그 깊이와 비교한다.

![그림 3-1 Shadow Mapping의 다중 패스](assets/diagrams/shadow_multipass.svg)

**그림 3-1 Spotlight별 depth 생성과 카메라 main pass의 연결.**

#### Light Space Transformation

광원 j의 뷰·투영 행렬을 $V_j^L,P_j^L$이라 하면 월드 위치의 광원 clip 좌표는 다음과 같다.

$$
\mathbf{p}_{clip,j}^L=P_j^LV_j^LM\mathbf{p}_o,
\qquad L_j^{matrix}=P_j^LV_j^L.
$$

$\mathbf{p}_o$는 로컬 정점, $M$은 객체 모델 행렬, $L_j^{matrix}$는 코드의 `lightSpaceMatrix`이다. [Renderer.cpp의 lightMatrix](../src/rendering/Renderer.cpp)는 광원 위치와 정규화 방향으로 `lookAt`을 구성하고 다음 원근 투영을 사용한다.

$$
\operatorname{FOV}_j=\min(175^\circ,2\theta_{outer,j}+2^\circ),
\quad aspect=1,\quad near=0.1,\quad far=30.
$$

Spotlight cutoff는 반각이므로 FOV에 두 배를 사용하며 2°의 여유를 둔다. 광원이 거의 수직을 향해 방향과 기본 up 벡터가 평행해지는 경우 `abs(direction.y)>0.98`에서 up을 `(0,0,1)`로 바꿔 `lookAt`의 기저 벡터가 퇴화하는 문제를 피한다.

#### Depth Map의 자원 구성

[ShadowMap](../src/rendering/ShadowMap.h)은 기본 1024×1024 해상도의 depth image 네 장을 하나의 `GL_TEXTURE_2D_ARRAY`에 보관한다. 내부 형식은 `GL_DEPTH_COMPONENT24`이며 광원 배열 인덱스와 texture layer를 일치시킨다. `glFramebufferTextureLayer`로 렌더 대상 layer를 선택하고 색 attachment가 없는 FBO에 대해 draw/read buffer를 `GL_NONE`으로 설정한다.

**표 3-1 Shadow Map 자원과 상태 설정**

| 설정 | 실제 값과 의미 |
| --- | --- |
| Depth 배열 | 1024×1024×4, `GL_DEPTH_COMPONENT24` |
| Sampler | `sampler2DArray`; 샘플 좌표의 세 번째 성분은 깊이가 아닌 layer |
| 기본 필터 | `GL_NEAREST`; 깊이 비교는 shader에서 수동 수행 |
| 경계 처리 | `GL_CLAMP_TO_BORDER`, border depth 1 |
| FBO | depth attachment만 사용, layer별 clear |
| Texture unit | diffuse 0, shadow array 1 |
| 광원 범위 | Spotlight 최대 4개, 비활성 광원은 depth pass 생략 |

#### Shadow Pass와 Main Pass

[Renderer::render](../src/rendering/Renderer.cpp)는 그림자가 활성화되면 depth shader를 사용하고 `GL_POLYGON_OFFSET_FILL`과 `glPolygonOffset(2,4)`를 적용한다. 활성 광원마다 행렬을 갱신하고 `beginLayer(j)`로 FBO·viewport·layer를 설정한다. 이후 일반 장면 객체 전체를 순회하여 모델 행렬을 전달하고 모든 유효 submesh를 그린다.

[shadow_depth.vert](../shaders/shadow_depth.vert)의 핵심은 다음 한 줄이다.

```glsl
gl_Position = lightSpaceMatrix * model * vec4(aPosition, 1.0);
```

[shadow_depth.frag](../shaders/shadow_depth.frag)는 비어 있는 `main`을 가진다. 색 계산은 하지 않지만 래스터화와 깊이 검사·저장으로 depth attachment를 채운다. 이 pass가 끝나면 framebuffer 0과 화면 크기의 viewport를 복원하고 polygon offset을 해제한다.

카메라 밖 객체도 화면 안 표면에 그림자를 드리울 수 있으므로 이 단계에는 카메라 Frustum Culling을 적용하지 않는다. 현재는 광원 Frustum에 대한 별도 CPU 컬링도 없다. `scene.lamps()`에 있는 Lamp 외형은 일반 객체 depth 순회에 포함되지 않아 그림자 생성 대상에서 제외한다. 모델의 선택적 region 제한은 `drawDepth()`에도 동일하게 적용한다.

#### 깊이 비교와 Shadow Bias

화면 pass의 [basic.frag::shadowFactor](../shaders/basic.frag)는 보간된 월드 fragment 위치 $\mathbf{x}$를 같은 광원 행렬로 투영한다.

$$
\mathbf{h}_j=L_j^{matrix}\begin{pmatrix}\mathbf{x}\\1\end{pmatrix},\qquad
\mathbf{q}_j=\frac{1}{2}\left(\frac{\mathbf{h}_{j,xyz}}{\max(h_{j,w},10^{-4})}\right)+\frac{1}{2}.
$$

$\mathbf{h}_j$는 clip 좌표, $\mathbf{q}_{j,xy}$는 depth map UV, $q_{j,z}$는 비교할 깊이이다. 일반적인 perspective divide의 w 나눗셈에 코드의 양수 epsilon 보호를 반영하였다. 좌표가 [0,1] 범위 밖이면 그림자 계수 0을 반환한다. 저장 깊이와 현재 깊이는 동일한 비선형 perspective depth이므로 이 비교에서 선형화할 필요는 없다.

$$
b_j=\max\left[b_0\left(1-\max(\mathbf{N}\cdot\mathbf{L}_j,0)\right),0.2b_0\right],
\qquad s_j=\mathbb{1}\left[q_{j,z}-b_j>D_j(\mathbf{q}_{j,xy})\right].
$$

$b_0$는 `shadowBias`, $b_j$는 입사각을 반영한 실제 bias, $D_j$는 저장 depth, $\mathbb{1}$은 조건이 참이면 1인 지시 함수이다. 현재 깊이가 bias를 고려해도 더 멀면 앞에 차폐물이 있다고 판단한다.

Shadow acne는 깊이 정밀도·샘플 위치 차이로 동일 표면이 자기 자신을 가리는 현상이다. 수신 표면의 비교 bias와 depth pass의 polygon offset을 함께 적용하여 완화한다. 반대로 bias가 너무 크면 접촉 그림자가 물체에서 떨어지는 peter-panning이 나타날 수 있다. UI 기본값은 0.0035이며 조절 범위는 0.0001~0.02이다.

그림자 계수는 Phong과 PBR 모두의 광원별 직접광에 `(1-shadow)`로 곱한다. 고정 ambient는 shadow로 감쇠하지 않는다. 활성 광원 수가 늘면 depth pass 반복과 화면 fragment의 depth lookup이 함께 늘어나므로 품질 개선에는 연산 비용이 따른다.

### 3.2 Percentage Closer Filtering

#### 목적과 필터 식

유한 해상도의 depth map을 단일 샘플로 비교하면 그림자 경계가 계단처럼 나타날 수 있다. Percentage Closer Filtering(PCF)은 주변 깊이를 각각 비교한 뒤 차폐 결과를 평균하여 경계를 완화한다. 현재 구현의 식은 다음과 같다.

$$
S_j=\frac{1}{9}\sum_{a=-1}^{1}\sum_{b=-1}^{1}
\mathbb{1}\left[q_{j,z}-b_j>D_j\left(\mathbf{q}_{j,xy}+
\rho\begin{pmatrix}a/W\\b/H\end{pmatrix}\right)\right].
$$

$S_j$는 최종 차폐율, $W,H$는 depth map 가로·세로 해상도, $\rho$는 `pcfRadius`이다. 여기서 식의 합 인덱스 b와 비교 bias $b_j$는 서로 다른 값이다. 9개 샘플 중 6개가 가려지면 $S_j=6/9$이고 해당 직접광은 $1/3$만 남는다. 이는 알고리즘 설명용 예이며 성능 측정값이 아니다.

#### 실제 Shader와 처리 순서

```glsl
vec2 texel = 1.0 / vec2(textureSize(shadowMaps, 0).xy);
// x,y = -1..1의 9개 위치에서 실행한다.
float depth = texture(shadowMaps,
    vec3(projected.xy + vec2(x,y) * texel * pcfRadius, index)).r;
blocked += projected.z - bias > depth ? 1.0 : 0.0;
```

핵심은 깊이값 평균 후 한 번 비교하는 것이 아니라 각 샘플에서 깊이를 비교하고 그 이진 결과를 평균한다는 점이다. `GL_NEAREST` 기반의 일반 depth sampler이므로 하드웨어 comparison sampler에 의존하지 않는다.

`pcfRadius` 기본값은 1이며 UI에서 0~2.5로 조절한다. 0이면 9회 모두 같은 좌표를 읽어 사실상 hard shadow가 되지만 shader의 반복과 texture lookup 수는 줄지 않는다. 반경을 키워도 커널은 항상 3×3이며 샘플 간격만 넓어진다.

PCF는 경계 필터링을 제공하며, 광원 면적이나 차폐물·수신 표면 거리로 penumbra를 계산하는 PCSS 또는 물리적 연성 그림자는 구현하지 않는다. Shadow OFF는 PCF 비교뿐 아니라 depth pass도 끈다. PCF 효과 비교에서는 Shadow ON을 유지하고 반경만 바꾸어야 한다.

### 3.3 Normal Mapping 구현 상태와 확장 설계

#### 현재 구현 상태

현재 소스에는 Normal Mapping이 없다. [Vertex](../src/rendering/Mesh.h)는 position·normal·UV만 저장하고 tangent·bitangent 속성이 없으며, [basic.vert](../shaders/basic.vert)와 [basic.frag](../shaders/basic.frag)에 TBN matrix, `normalMap` sampler 또는 법선 맵 디코딩 경로가 없다. 에셋 폴더에 normal 이미지가 존재하는 것만으로 기능이 구현되었다고 판단하지 않는다.

현재 표면 방향은 OBJ/Plane의 정점 법선을 역전치 모델 행렬로 변환하고 fragment에서 재정규화하여 얻는다. 삼각형 내부의 보간 조명은 가능하지만, 정점에 없는 직물 결이나 미세 요철의 방향 변화를 텍스처로 표현하지는 못한다. Roughness는 미세면 분포를 바꾸는 scalar이고 법선의 공간적 요철을 복원하는 Normal Mapping과 역할이 다르다.

![그림 3-2 현재 법선 처리와 Normal Mapping 확장 설계](assets/diagrams/normal_mapping_scope.svg)

**그림 3-2 위쪽은 현재 실행 경로이고 아래쪽은 미구현 확장 설계이다.** 요청한 Tangent Space 변환의 설명을 실제 구현과 구분하여 제시한다.

#### Tangent Space와 TBN의 이론적 확장

향후 확장에서는 UV의 U·V 방향에 대응하는 접선 $\mathbf{T}$와 종법선 $\mathbf{B}$, 표면 법선 $\mathbf{N}$으로 국소 기저를 구성한다. 삼각형의 월드 또는 로컬 위치 차이를 $\mathbf{e}_1=\mathbf{p}_1-\mathbf{p}_0$, $\mathbf{e}_2=\mathbf{p}_2-\mathbf{p}_0$, UV 차이를 $(\Delta u_1,\Delta v_1)$, $(\Delta u_2,\Delta v_2)$라 하면 다음과 같다.

$$
\delta=\Delta u_1\Delta v_2-\Delta u_2\Delta v_1,\qquad
\mathbf{T}=\frac{\Delta v_2\mathbf{e}_1-\Delta v_1\mathbf{e}_2}{\delta},\quad
\mathbf{B}=\frac{-\Delta u_2\mathbf{e}_1+\Delta u_1\mathbf{e}_2}{\delta}.
$$

$\delta$가 0에 가까운 UV는 별도 예외 처리가 필요하다. Tangent를 월드 공간으로 변환한 후 법선과 직교화하고, UV handedness에 맞는 부호 h로 bitangent를 복원할 수 있다.

$$
\mathbf{T}_w=\operatorname{normalize}\left(\widetilde{\mathbf{T}}_w-
\mathbf{N}_w(\mathbf{N}_w\cdot\widetilde{\mathbf{T}}_w)\right),\quad
\mathbf{B}_w=h(\mathbf{N}_w\times\mathbf{T}_w),\quad
TBN=[\mathbf{T}_w\ \mathbf{B}_w\ \mathbf{N}_w].
$$

$\widetilde{\mathbf{T}}_w$는 모델 행렬의 선형 부분으로 변환한 접선, $\mathbf{N}_w$는 역전치로 변환한 단위 법선, h는 ±1의 기저 방향 부호이다. 법선 맵 RGB 샘플 $\mathbf{c}_n$을 [0,1]에서 [-1,1]로 복원한 뒤 조명과 같은 좌표계로 옮긴다.

$$
\mathbf{n}_t=\operatorname{normalize}(2\mathbf{c}_n-\mathbf{1}),\qquad
\mathbf{N}'_w=\operatorname{normalize}(TBN\mathbf{n}_t).
$$

이 확장에서는 $\mathbf{N}'_w$로 Phong/PBR의 N을 대체하며 normal map은 색 데이터가 아니므로 gamma 변환하지 않는다. 현재 로더의 V 뒤집기, 맵의 Y 채널 규약, 비균일·음수 스케일의 handedness도 함께 검증해야 한다. 이 절의 수식과 그림은 후속 설계이며 현재 구현 결과·시연 전후 이미지로 제시하지 않는다.

### 3.4 Physically Based Rendering

#### 도입 목적과 구현 범위

Phong의 독립적인 Ks/Ns 조절보다 재질 의미를 직접 연결하기 위해 Albedo·Metallic·Roughness 기반 반사 모델을 도입하였다. PBR은 재질과 빛의 상호작용을 물리적 제약과 연관 지어 구성하는 접근이며, 본 프로젝트는 직접광에 대한 Cook–Torrance 계열 microfacet BRDF를 구현한다. 미세면 기반 반사 모델의 배경은 [Cook와 Torrance의 논문](https://www.graphics.cornell.edu/~westin/consortium-home/cook-tog.pdf)에 설명되어 있다. 현재 Shader는 원 논문의 모든 모델을 재현하는 대신 아래의 GGX·Smith 근사·Schlick 조합을 사용한다.

#### 재질 파라미터와 전달 경로

Albedo $\mathbf{a}$는 선형 공간의 기저 색, metallic m은 금속성 보간 계수, roughness r은 미세면 방향 분포를 제어하는 값이다. [ExhibitionBuilder](../src/scene/ExhibitionBuilder.cpp)의 배치 값은 SceneObject의 override 필드에 저장하고, Renderer는 `hasMaterialOverride`에 따라 객체별 값과 submesh Material 값 중 하나를 선택하여 uniform으로 전달한다. 같은 Model을 공유해도 객체별 재질은 달라질 수 있다.

**표 3-2 식탁 위 비교 오브젝트의 실제 재질 설정**

| 오브젝트 | 비교용 재질 명칭 | Metallic | Roughness | 저장 배치 기록의 프리셋 번호 |
| --- | --- | ---: | ---: | ---: |
| 작은 `chair2` | 금속 | 1.00 | 0.20 | 2 |
| 작은 `chair4` | 패브릭 | 0.00 | 0.85 | 1 |
| `bedsideTable2` | 나무 | 0.05 | 0.32 | 3 |
| 작은 `Table2` | 유리 표면 비교 | 0.00 | 0.08 | 4 |

현재 실행 코드는 [가구 배열](../src/scene/ExhibitionBuilder.cpp)에 숫자를 직접 보관한다. 프리셋 번호는 [과거 배치 export](../local-docs/furniture_layout_export.txt)에 남은 대응 정보이며 현재 SceneObject의 프리셋 열거형이나 UI 선택 상태가 아니다. 나무의 0.05는 프로젝트가 선택한 근사값이며, 실제 목재가 5% 금속이라는 물성 해석은 하지 않는다. 유리 항목은 저거칠기 불투명 표면이다.

일반 가구의 기본값은 m=0, r=0.55이다. 로더는 MTL의 Pm/Pr 및 map 필드를 해석하지만 `Office Props`가 아닌 모델의 PBR map 참조를 초기화하는 legacy 분기가 있다. `useAuthoredPbr` 함수 인자는 현재 본문에서 사용되지 않는다. 더 결정적으로 Renderer는 `useMetallicTexture`, `useRoughnessTexture`, `useAoTexture`, `packedOrmTexture`를 모두 0으로 전송한다. 따라서 현재 장면의 활성 PBR 경로는 diffuse texture와 scalar metallic/roughness이며 normal·metallic·roughness·AO texture 기반 PBR로 기술하지 않는다.

#### BRDF와 다중 직접광 합산

BRDF(Bidirectional Reflectance Distribution Function)는 입사 방향의 빛이 출사 방향으로 얼마나 반사되는지 나타낸다. 현재 구현은 연속 환경광 적분 대신 활성 Spotlight의 유한 합을 계산한다.

$$
\mathbf{L}_o=0.06\mathbf{a}A_O+
\sum_j\left(\mathbf{f}_{d,j}+\mathbf{f}_{s,j}\right)
\odot\mathbf{E}_j\max(\mathbf{N}\cdot\mathbf{L}_j,0)(1-S_j).
$$

$\mathbf{L}_o$는 표시 변환 전의 누적 색, $\mathbf{E}_j$는 2.7·2.8절의 광원색·세기·감쇠·cone 가중치, $S_j$는 PCF 차폐율이다. $A_O$는 AO 계수이나 현재 AO map 비활성 상태에서 1이다. $\mathbf{f}_d$는 난반사 BRDF, $\mathbf{f}_s$는 정반사 BRDF이다. 맨 앞의 ambient 항은 화면 가독성을 위한 고정 근사이며 환경광 적분값은 아니다.

$$
\mathbf{H}=\operatorname{normalize}(\mathbf{V}+\mathbf{L}),\quad
n_v=\max(\mathbf{N}\cdot\mathbf{V},0),\quad
n_l=\max(\mathbf{N}\cdot\mathbf{L},0),\quad
n_h=\max(\mathbf{N}\cdot\mathbf{H},0).
$$

$\mathbf{H}$는 시선과 입사 방향의 half vector이고, 이후 D·G·F 계산은 각 광원마다 수행한다. 아래 수식의 $\varepsilon=10^{-4}$는 실제 Shader의 분모 보호값이다.

#### Cook–Torrance Specular BRDF와 GGX 분포

$$
\mathbf{f}_s=\frac{D(\mathbf{N},\mathbf{H},r)G(\mathbf{N},\mathbf{V},\mathbf{L},r)\mathbf{F}(\mathbf{V},\mathbf{H})}
{\max(4n_vn_l,\varepsilon)}.
$$

D는 미세면 법선 분포, G는 미세면 사이의 masking/shadowing, F는 각도에 따른 반사율이다. GGX는 [Walter 등의 microfacet 논문](https://www.graphics.cornell.edu/~bjw/microfacetbsdf.pdf)에서 다루는 분포이다. 프로젝트의 `distributionGGX`는 다음 형태를 사용한다.

$$
r=\operatorname{clamp}(roughness,0.04,1),\qquad
\alpha=r^2,\qquad
D=\frac{\alpha^2}{\max\left(\pi\left[n_h^2(\alpha^2-1)+1\right]^2,\varepsilon\right)}.
$$

`a=r*r`, `a2=a*a`이므로 코드의 a2는 r의 네제곱이다. 낮은 r은 좁고 선명한 하이라이트, 높은 r은 넓은 하이라이트를 의도한다. 다만 분모 보호값은 극저거칠기의 peak를 제한할 수 있어 이상적인 수식과 수치적 결과가 완전히 같지는 않다.

#### Smith Geometry Function의 Schlick-GGX 근사

$$
k=\frac{(r+1)^2}{8},\quad
G_1(n)=\frac{n}{\max(n(1-k)+k,\varepsilon)},\quad
G=G_1(n_v)G_1(n_l).
$$

이는 직접광에 사용하는 Schlick-GGX 근사를 두 방향에 곱한 형태이며 함수 `geometrySchlickGGX`와 `geometrySmith`에 대응한다. 별도 가구가 빛을 차단하는 Shadow Mapping은 장면 규모의 가림이고, G는 재질 미세면 규모의 가림이다. 따라서 G와 shadow 계수를 함께 적용한다.

#### Fresnel-Schlick와 에너지 분배

$$
\mathbf{F}_0=(1-m)\begin{pmatrix}0.04\\0.04\\0.04\end{pmatrix}+m\mathbf{a},\qquad
\mathbf{F}=\mathbf{F}_0+(\mathbf{1}-\mathbf{F}_0)
\left(1-\max(\mathbf{H}\cdot\mathbf{V},0)\right)^5.
$$

$\mathbf{F}_0$는 수직 입사에 가까운 기본 반사율이다. 비금속은 공통 0.04를 사용하고 금속은 albedo를 반사색으로 사용한다. m=1이면 정반사가 색을 가지며, 아래 식의 난반사는 0이 된다.

$$
\mathbf{k}_d=(\mathbf{1}-\mathbf{F})(1-m),\qquad
\mathbf{f}_d=\mathbf{k}_d\odot\frac{\mathbf{a}}{\pi}.
$$

`(1-F)`는 정반사로 배분한 몫을 난반사에서 제외하고 `(1-m)`은 금속의 난반사를 제거한다. 이는 에너지 분배를 고려한 직접광 구성이나, 고정 ambient·단일 산란 microfacet·수치 clamp 등을 포함한 현재 전체 렌더러를 엄밀한 에너지 보존 광전달 시스템으로 주장하지 않는다.

#### 실제 Fragment Shader의 계산 순서

![그림 3-3 PBR BRDF 계산 파이프라인](assets/diagrams/pbr_brdf_pipeline.svg)

**그림 3-3 scalar 재질과 각 Spotlight를 결합하는 현재 PBR 경로.**

1. Unlit 객체이면 `unlitColor`와 opacity를 출력하고 종료한다.
2. Diffuse texture×tint 또는 objectColor로 기저 색을 얻는다.
3. PBR 모드에서 `pow(sampledAlbedo,2.2)`로 근사 선형화한다.
4. Metallic을 [0,1], roughness를 [0.04,1]로 제한하고 AO·ambient를 준비한다.
5. 보간 법선을 normalize하고 시선 V를 구한다.
6. 각 활성 광원에서 L·거리·cone·감쇠·PCF shadow를 구한다.
7. H·F0·D·G·F를 계산하고 난반사·정반사를 합한다.
8. Radiance, `max(N·L,0)`, `(1-shadow)`를 곱해 누적한다.
9. `pow(max(lighting,0),1/2.2)`로 출력 색을 변환하고 알파 1로 출력한다.

핵심 결합 코드는 다음과 같다.

```glsl
vec3 diffuse = (1.0-F)*(1.0-pbrMetallic)*albedo/3.14159265;
lighting += (diffuse + specular) * radiance * diffuseAmount * (1.0-shadow);
```

텍스처는 `GL_RGBA8`로 올리므로 sRGB 내부 형식의 자동 디코딩을 쓰지 않는다. 지수 2.2는 정확한 sRGB 구간별 전달 함수의 근사이며, Phong 모드는 같은 변환을 적용하지 않는다. PBR의 배경색에도 Renderer가 0.55를 곱한다. 따라서 두 모드의 화면 차이는 BRDF만의 통제 실험이 아니며 ambient·색 공간·배경 처리 차이도 포함한다.

**표 3-3 Phong과 현재 PBR 경로 비교**

| 항목 | Phong | Direct Lighting PBR |
| --- | --- | --- |
| 재질 주요 변수 | Kd, Ks, Ns | Albedo, metallic, roughness |
| 정반사 | 반사 벡터와 시선의 지수 | GGX D × Smith 근사 G × Fresnel F |
| 난반사 | Albedo×N·L | `(1-F)(1-metallic)albedo/π`×N·L |
| 광원·그림자 | 공통 Spotlight와 PCF | 같은 Spotlight와 PCF |
| Ambient | 0.12×albedo | 0.06×albedo×AO, 현재 AO=1 |
| 색 공간 | 기존 sampled 값 사용 | 입력·출력의 수동 gamma 근사 |
| 환경 반사 | 없음 | IBL 없음 |

현재 PBR은 직접광 재질 비교를 제공한다. IBL, HDR 환경 맵, irradiance/prefiltered map, BRDF LUT, tone mapping, clearcoat, 직물 전용 BRDF, 굴절·투과는 포함하지 않는다. 금속은 난반사가 사라지므로 Spotlight의 정반사가 시선으로 들어오지 않는 방향에서 어둡게 나타날 수 있다. 이를 환경 반사가 구현된 결과로 해석하지 않는다.

### 3.5 Frustum Culling

#### 구현 목적과 View Frustum

카메라 화면 밖 객체도 draw를 제출하면 CPU의 uniform·호출 준비와 GPU의 정점 처리를 사용한다. Frustum Culling은 화면에 들어올 가능성이 없는 객체를 draw 전에 CPU에서 제외한다. 이미 제출된 fragment를 비교하는 Depth Test나 화면 안의 차폐 객체를 제거하는 Occlusion Culling과 구별한다.

원근 카메라의 시야체는 left·right·bottom·top·near·far 여섯 평면으로 둘러싸인 절두체이다. [Frustum](../src/scene/Frustum.cpp)은 카메라의 $C=PV$에서 평면을 추출하고 객체 World AABB와 교차 가능성을 검사한다.

#### 평면 추출과 좌표계

OpenGL의 현재 clip 범위는 다음과 같다.

$$
-w\le x\le w,\qquad -w\le y\le w,\qquad -w\le z\le w.
$$

C의 행을 $\mathbf{r}_0,\mathbf{r}_1,\mathbf{r}_2,\mathbf{r}_3$라 하면 left 조건 $x+w\ge0$은 $(\mathbf{r}_0+\mathbf{r}_3)\cdot\mathbf{p}_w\ge0$이므로 다음 평면을 얻는다.

**표 3-4 View Projection 행렬에서 추출하는 평면**

| 평면 | 4차원 계수 |
| --- | --- |
| Left | r3+r0 |
| Right | r3−r0 |
| Bottom | r3+r1 |
| Top | r3−r1 |
| Near | r3+r2 |
| Far | r3−r2 |

GLM은 `m[column][row]`이므로 `m[0]`을 행으로 사용하지 않고 다음처럼 각 행의 성분을 재구성한다.

```cpp
const glm::vec4 r0(m[0][0], m[1][0], m[2][0], m[3][0]);
```

계수 $(a,b,c,d)$의 법선 길이로 네 성분을 모두 나눠 단위 법선 $\mathbf{n}$과 거리 계수 d를 얻는다. 내부 방향은 $\mathbf{n}\cdot\mathbf{x}+d\ge0$이다. 이 near 평면식은 현재 OpenGL의 깊이 clip 규약을 전제로 한다.

#### Bounding Volume 구성

AABB(Axis-Aligned Bounding Box)는 각 축의 최소·최대 좌표 $\mathbf{b}_{min},\mathbf{b}_{max}$로 형상을 감싼다. Mesh는 정점에서 로컬 경계를 계산하고 Model은 최종 submesh의 경계 합집합을 제공한다. Renderer의 `objectBounds()`가 객체 유형에 맞는 경계를 선택한다.

$$
\mathbf{b}_{min}^w=\min_{k\in\{0,\ldots,7\}}(M\mathbf{c}_k)_{xyz},\qquad
\mathbf{b}_{max}^w=\max_{k\in\{0,\ldots,7\}}(M\mathbf{c}_k)_{xyz}.
$$

$\mathbf{c}_k$는 로컬 min/max 조합으로 얻은 동차 corner 8개이며 min/max는 성분별 연산이다. [Frustum::transform](../src/scene/Frustum.cpp)은 이 8개를 모두 변환하여 World AABB를 재구성한다. 최소점·최대점 두 개만 변환하면 회전 후 극값을 놓칠 수 있다. 현재 방법은 회전과 비균일·음수 스케일을 포함한 affine 변환에 대응한다. 회전된 형상보다 World AABB가 넓어지는 경우 일부 불필요한 후보를 유지할 수 있다.

#### Positive Vertex 판정

평면 법선 방향으로 내적이 가장 큰 corner를 선택한다.

$$
v_i=\begin{cases}b_{max,i}^w&n_i\ge0\\b_{min,i}^w&n_i<0\end{cases},\qquad
\mathbf{n}\cdot\mathbf{v}+d<0\ \Rightarrow\ \text{객체 제외}.
$$

i는 x·y·z 축이다. 가장 내부에 도달할 가능성이 큰 corner도 음수이면 AABB 전체가 해당 평면 밖이다. 어느 한 평면에서 이 조건을 만족하면 즉시 false를 반환한다. 여섯 평면을 모두 통과하면 렌더링 후보로 유지한다. 이는 보수적인 교차 가능성 검사이며 실제 픽셀 가시성이나 모든 분리축을 검사하는 정확한 다면체 교차 판정은 아니다.

#### Renderer에서의 대상 선별

![그림 3-4 Frustum Culling의 객체 판정 파이프라인](assets/diagrams/frustum_culling.svg)

**그림 3-4 카메라 평면과 World AABB를 이용한 main pass 후보 선별.**

```cpp
if (settings_.frustumCullingEnabled &&
    !f.intersects(Frustum::transform(objectBounds(o), o.transform.modelMatrix()))) {
    ++statistics_.culledObjects;
    continue;
}
```

통과한 객체만 `visibleObjects`를 늘리고 uniform·texture 설정과 Mesh draw로 진행한다. 컬링 단위는 객체 전체이며 내부 submesh별 Frustum 검사는 수행하지 않는다. 모델 region 제한이 있어도 컬링 경계는 모델 전체 경계를 사용한다. Lamp 외형·cone·marker·ImGui는 별도 경로이므로 이 컬링과 일반 객체 통계에 포함되지 않는다.

정상 장면에서 `totalObjects = visibleObjects + culledObjects`가 성립한다. 다만 `visibleObjects`는 실제 보이는 픽셀을 가진 객체 수가 아니라 컬링 후 남긴 객체 수이다. 컬링 OFF일 때는 모든 일반 객체를 이 후보 수에 포함한다.

#### Draw Call과 CPU 비용의 관계

모델이 submesh 여러 개로 나뉘므로 객체 한 개를 제외하면 여러 draw를 생략할 수 있다. 이를 단순 비용 모델로 표현하면 다음과 같다.

$$
\Delta T\approx T_{saved\ submission}+T_{saved\ GPU}-T_{AABB/plane\ test}.
$$

$T_{saved\ submission}$은 생략한 uniform·binding·draw 제출 시간, $T_{saved\ GPU}$는 줄어든 GPU 처리 부담, $T_{AABB/plane\ test}$는 CPU 검사 비용이다. 실제 프레임 시간은 CPU/GPU 비동기 실행과 표시 대기에 영향을 받으므로 이 식을 CSV에서 분리 측정한 시간의 등식으로 해석하지 않는다.

현재는 ON일 때 객체마다 모델 변환·8 corner 재계산·최대 6평면 검사를 수행하고, OFF에서도 Frustum 평면 자체는 갱신한다. Shadow pass 비용은 카메라 컬링으로 줄지 않는다. 따라서 Draw Call 감소율과 FPS 개선율이 같을 필요가 없으며 장면이 작거나 화면 표시가 병목이면 검사 비용 대비 이득이 작을 수 있다. 실제 성능 비교는 4.3절의 사용자 입력 영역에서 다룬다.

### 3.6 기타 추가 기능과 측정 구조

조명 debug cone은 길이 7과 `tan(outerCutoff)×7` 반경의 기하를 광원 방향에 맞춰 그린다. 이는 조사 방향의 시각적 보조이며 실제 거리 감쇠가 끊기는 경계를 뜻하지 않는다. 광원 marker는 활성 광원 위치 부근의 작은 구형 Mesh로 표시한다. 반투명 cone 단계는 blending을 활성화하고 depth write를 끈 뒤 완료 시 복원한다.

[CullingBenchmark](../src/rendering/CullingBenchmark.cpp)는 원래 컬링 설정을 저장하고 OFF 워밍업 0.5초→OFF 샘플링→ON 워밍업 0.5초→ON 샘플링 순서로 실행한다. 기본 샘플링 시간은 모드당 3초이고 UI는 1~15초 범위를 제공한다. 클래스 내부 입력은 1~30초로 제한한다. 완료나 취소 시 원래 컬링 상태를 복원한다.

프레임 시간은 `Application::run`의 루프 시작부터 swap 완료 후까지 `glfwGetTime()`으로 잰 CPU 경과시간이다. 이벤트·UI·렌더 제출·swap 대기를 포함하며 GPU timer query가 아니다. 크기 변경·최소화·포커스 상실 시 비교 측정을 취소한다. 평균 FPS는 순간 FPS의 산술평균이 아니라 전체 샘플 프레임 수를 전체 시간으로 나눈 값이다.

**표 3-5 Renderer 통계와 CSV 필드의 의미**

| 항목 | 의미와 집계 범위 |
| --- | --- |
| `totalObjects` | `scene.objects()`의 수; Lamp 제외 |
| `visibleObjects` | main pass 컬링 후 유지한 일반 객체 수 |
| `culledObjects` | main pass에서 제외한 일반 객체 수 |
| `mainDrawCalls` | 일반 모델의 유효 submesh draw와 일반 Mesh 분기 수; Lamp·cone·marker·ImGui 제외 |
| `shadowDrawCalls` | 이름과 달리 광원별 일반 객체 순회 횟수; 실제 submesh GPU draw 수가 아님 |
| `shadow_object_passes` | 위 shadow 통계의 의미를 드러낸 CSV 명칭 |
| `frame_ms` | swap까지 포함한 전체 프레임 CPU 경과시간 |
| Culling 판정 비용 | 독립 timer가 없어 현재 CSV로 직접 산출할 수 없음 |

일반 Mesh 분기는 유효 Mesh 유무와 별개로 main 통계를 증가시키는 구조이나 현재 실내 Plane은 정상 Mesh를 가진다. Shadow 통계는 유효 모델 부분의 수와 관계없이 객체당 한 번 증가하므로 실제 GPU draw로 과대 해석하지 않는다. 이 구분은 성능 결과를 기술할 때 유지한다.

## 4장 실행 및 시연 결과

### 4.1 실행 구성과 시연 조건

Windows 배포본은 `FURNITURE_EXHIBITION.exe`, `assets/`, `shaders/`를 같은 폴더에 둔다. 현재 [main.cpp](../main.cpp)는 `GetModuleFileNameW`로 실행 파일 폴더를 찾아 작업 경로로 선택하며, CMake의 resource macro는 그 기준의 상대 경로를 사용한다. Release 빌드는 정적 C/C++ runtime과 `glfw3_mt`를 사용하도록 구성하였다. Debug 빌드는 개발용 runtime을 사용하므로 일반 배포에는 Release를 사용한다. 상세 실행 안내는 [RUNNING.txt](../RUNNING.txt)에 있다.

시각 비교에서는 카메라 위치·yaw/pitch·framebuffer 크기·조명 색·세기·방향·cutoff를 동일하게 유지하고 비교 대상 옵션만 바꾼다. 이 보고서 작성에서는 새 실행 화면을 촬영하지 않았다. 아래 그림 위치는 필요한 실측 이미지의 삽입 자리이며 생성 이미지나 에셋의 미리보기를 실행 결과로 대체하지 않는다. 촬영 목록은 [스크린샷 안내](assets/screenshots/README.md)에 별도로 보관한다.

### 4.2 기능별 시각 결과의 삽입 위치

**그림 4-1 전체 전시장 실행 화면 — 삽입 예정.**

> 파일: `assets/screenshots/fig_4_1_exhibition.png`  
> 촬영 조건: 전시장 입구 부근에서 실내 가구와 천장 광원이 함께 보이도록 구성한다. 해상도·Shading mode·Shadow/Culling 상태를 캡션에 기록한다. 가구 전체 배치와 바닥·벽 텍스처를 확인한다.

**그림 4-2 카메라 이동과 다중 Spotlight 상호작용 — 삽입 예정.**

> 파일: `assets/screenshots/fig_4_2_interaction.png`  
> 촬영 조건: 동일 장면의 이동 전후 시점과, 한 광원만 켠 상태 및 다른 색의 복수 광원을 켠 상태를 구분하여 배열한다. UI의 Enabled·Color·Intensity·Rotation·cutoff 값을 함께 기록한다. Debug cone을 표시할 때 실제 유한 조명 범위로 오인하지 않도록 설명한다.

**그림 4-3 Shadow Mapping 적용 전후 — 삽입 예정.**

> 파일: `assets/screenshots/fig_4_3_shadow_comparison.png`  
> 촬영 조건: 바닥과 가구 접촉 그림자가 보이는 시점과 광원 하나를 고정한다. Phong 모드에서 Shadow OFF/ON만 바꾼 좌우 이미지를 사용한다. ON 이미지에는 bias와 PCF radius를 기록한다. 광원 이동이나 카메라 이동을 함께 바꾸지 않는다.

**그림 4-4 PCF 적용 전후 — 삽입 예정.**

> 파일: `assets/screenshots/fig_4_4_pcf_comparison.png`  
> 촬영 조건: Shadow ON, bias와 카메라·광원을 고정하고 radius 0과 1 또는 2.5를 비교한다. 동일 그림자 경계를 동일 배율로 확대한다. Radius 0에서도 9회 lookup은 수행하므로 시각적 hard shadow 기준으로만 설명한다.

**그림 4-5 Phong과 Direct Lighting PBR 비교 — 삽입 예정.**

> 파일: `assets/screenshots/fig_4_5_phong_pbr.png`  
> 촬영 조건: 식탁과 재질 비교 오브젝트가 보이는 고정 시점에서 mode만 전환한다. 조명·Shadow·PCF 값을 기록한다. 두 모드의 gamma·ambient·배경 처리도 다르므로 화면 밝기 차이를 BRDF 하나의 영향으로 단정하지 않는다.

**그림 4-6 Metallic과 Roughness에 따른 재질 예시 — 삽입 예정.**

> 파일: `assets/screenshots/fig_4_6_materials.png`  
> 촬영 조건: PBR 모드에서 식탁 위 네 축소 모형을 촬영하고 표 3-2의 객체명·m·r을 표시한다. 금속·패브릭·나무·유리 표면의 하이라이트 차이를 관찰한다. 형상·색도 서로 다르므로 roughness 하나만 통제한 실험으로 기술하지 않는다. 현재 UI에는 parameter sweep 기능이 없다.

Normal Mapping은 현재 미구현이므로 적용 전후 실행 화면을 배정하지 않는다. 그림 3-2는 현재 법선 처리와 확장 설계의 차이를 설명하는 그림이며 실행 결과가 아니다. 향후 기능을 구현한 경우에만 같은 기하·광원·시점에서 normal map ON/OFF를 촬영하여 이 절을 확장한다.

### 4.3 Frustum Culling 성능 비교

#### 측정 환경과 실험 조건 입력

벤치마크 결과는 사용자가 직접 작성한다. 기존 CSV는 `performance-results/`에 보관되어 있으나 본문 표·그래프에는 그 수치를 전사하지 않았다. 측정값을 입력하기 위한 [CSV 양식](assets/charts/data/benchmark_results_template.csv)과 [그래프 작성 지침](assets/charts/README.md)을 제공한다. 아래 빈칸은 0 또는 측정 실패를 뜻하지 않는다.

**표 4-1 벤치마크 환경과 실험 조건 — 사용자 입력**

| 항목 | 기록 |
| --- | --- |
| CPU / GPU / RAM | [입력] |
| OS / GPU driver | [입력] |
| 실행 binary의 Release/Debug / 최종 커밋 | [입력] |
| Framebuffer 해상도 / 디스플레이 주사율 | [입력] |
| VSync / driver frame limiter | [입력 또는 미확인] |
| 카메라 위치·yaw·pitch / 시점 스크린샷 | [입력] |
| 광원별 Enabled·위치·방향·색·세기·cutoff | [입력] |
| Phong/PBR / Shadow ON/OFF | [입력] |
| Shadow bias / PCF radius | [입력] |
| 모드별 샘플링 시간 / 워밍업 / 반복 횟수 | [입력] |
| 사용한 summary / frames CSV 파일명 | [입력] |

#### 측정 방법과 지표 정의

`Measure OFF -> ON`은 같은 시점을 고정하고 각 모드의 워밍업을 제외하여 샘플을 수집한다. 출력은 두 행의 `_summary.csv`와 모든 샘플 프레임의 `_frames.csv`이다. 시간 측정과 통계 범위는 3.6절을 따른다. 동일 환경의 반복 측정인지 서로 다른 시점의 측정인지 구분하고, 조건이 다른 결과를 하나의 평균 향상률로 합치지 않는다.

$$
FPS=\frac{N_f}{\sum_{i=1}^{N_f}t_i},\qquad
\overline{T}_{ms}=\frac{1000\sum_{i=1}^{N_f}t_i}{N_f},\qquad
\overline{D}=\frac{\sum_{i=1}^{N_f}D_i}{N_f}.
$$

$N_f$는 샘플 프레임 수, $t_i$는 각 프레임의 초 단위 CPU 경과시간, $D_i$는 main draw count이다. 순간 FPS의 평균 대신 전체 처리량을 사용한다. 성능 변화와 호출 감소는 다음과 같이 계산한다.

$$
\Delta FPS_{\%}=100\left(\frac{FPS_{ON}}{FPS_{OFF}}-1\right),\qquad
R_{draw,\%}=100\left(1-\frac{\overline{D}_{ON}}{\overline{D}_{OFF}}\right),
$$

$$
R_{time,\%}=100\left(1-\frac{\overline{T}_{ON}}{\overline{T}_{OFF}}\right).
$$

OFF·ON은 같은 비교의 컬링 상태이며, 0인 기준값에는 나눗셈을 적용하지 않는다. 현재 CSV에는 컬링 함수만의 CPU 소요시간과 GPU timer 결과가 없으므로 전체 프레임 차이를 컬링 판정 비용으로 대입하지 않는다. 독립 측정 항목은 `측정하지 않음`으로 기재한다.

**표 4-2 컬링 적용 전후 평균 FPS와 프레임 시간 — 사용자 입력**

| 실험 ID | OFF FPS | ON FPS | FPS 변화율 % | OFF 평균 ms | ON 평균 ms | 시간 감소율 % |
| --- | --- | --- | --- | --- | --- | --- |
| R1 | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] |
| R2 | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] |
| R3 | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] |
| R4 | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] |

**표 4-3 컬링 전후 객체와 Draw Call — 사용자 입력**

| 실험 ID | 전체 객체 | OFF 유지 객체 | ON 유지 객체 | ON 제외 객체 | OFF main draw | ON main draw | Draw 감소율 % |
| --- | --- | --- | --- | --- | --- | --- | --- |
| R1 | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] |
| R2 | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] |
| R3 | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] |
| R4 | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] | [입력] |

**표 4-4 측정 신뢰성과 보조 지표 — 사용자 입력**

| 실험 ID | OFF/ON 프레임 수 | OFF/ON 샘플 초 | OFF/ON shadow 객체-pass | CPU 컬링 독립 시간 | 결과 해석 |
| --- | --- | --- | --- | --- | --- |
| R1 | [입력] | [입력] | [입력] | 측정하지 않음 | [입력] |
| R2 | [입력] | [입력] | [입력] | 측정하지 않음 | [입력] |
| R3 | [입력] | [입력] | [입력] | 측정하지 않음 | [입력] |
| R4 | [입력] | [입력] | [입력] | 측정하지 않음 | [입력] |

#### 성능 그래프 삽입 위치

**그림 4-7 실험별 컬링 OFF/ON 평균 FPS — 사용자 작성 후 삽입한다.** X축은 실험 ID, Y축은 FPS이며 OFF·ON 막대를 나란히 표시한다. 반복 실험의 오차 막대는 실제 반복 자료가 있을 때만 추가한다.

**그림 4-8 실험별 평균 프레임 시간 — 사용자 작성 후 삽입한다.** Y축은 ms/frame이며 낮을수록 짧은 시간이다. FPS와 단위가 다르므로 별도의 그래프로 작성한다.

**그림 4-9 Main Draw Call과 유지 객체 수 — 사용자 작성 후 삽입한다.** 호출 수와 객체 수를 별도 패널에 표시하고 Lamp·UI draw 제외 범위를 캡션에 명시한다.

**그림 4-10 프레임 시간 추이 — 사용자 작성 후 삽입한다.** `_frames.csv`의 `elapsed_ms`와 `frame_ms`를 사용하고 OFF·ON을 구분한다. 워밍업은 제외하며 이상치를 임의 삭제하지 않는다.

#### 결과 해석 입력

> [실험 ID와 조건을 명시하여 실제 값으로 작성한다.] 컬링으로 줄어든 main draw 및 객체 수와 전체 프레임 시간의 관계를 설명한다. Shadow 객체-pass가 유지되는지 확인하고 VSync·광원 수·fragment 처리·CPU 검사 비용이 전체 성능에 미친 가능한 영향을 구분한다. 값이 비슷하거나 ON이 느린 경우도 측정 결과 그대로 기록한다. 현재 측정은 GPU 시간이나 독립 컬링 비용을 제공하지 않으므로 그 원인을 수치로 단정하지 않는다.

### 4.4 시각 결과와 측정 결과의 검증 기준

Shadow OFF/ON 비교는 카메라·광원을 유지한 채 차폐 효과가 달라지는지 확인한다. PCF 비교는 같은 그림자 경계의 평활화만 평가한다. Phong/PBR 비교는 하이라이트·금속성·색 공간의 복합 차이를 기록한다. Culling OFF/ON은 같은 시점에서 보이는 장면이 유지되는지 확인하고, 일부만 화면에 걸친 객체가 잘못 사라지지 않는지 점검한다.

성능값 작성 후에는 summary의 샘플 수·시간·평균과 frames의 재계산값을 대조한다. `total = visible + culled`와 Shadow OFF의 shadow 객체-pass 0 여부를 확인한다. 현재 본문에는 사용자 요청에 따라 벤치마크 숫자를 입력하지 않았으므로 특정 성능 개선율을 결론으로 제시하지 않는다.

## 5장 팀원별 수행 업무 및 기여도

### 5.1 역할 분담

사용자가 확인한 역할에 따라 A는 기본 기능과 PBR, B는 Frustum Culling, C는 Shadow Mapping을 담당한다. 다음 표의 기술 항목은 담당 기능과 코드의 연결을 보여 주며, 문서·발표 업무와 최종 기여도는 팀에서 추가 확인한다.

**표 5-1 팀원별 담당 기능과 제출 정보**

| 팀원 | 실명·학번 | 담당 기능 | 세부 구현 범위 | 문서·발표 업무 | 기여도 |
| --- | --- | --- | --- | --- | --- |
| A | [입력] | 기본 기능 구현, PBR | 모델·Mesh·카메라·텍스처·조명·UI 등 기본 파이프라인, scalar 재질과 Cook–Torrance D/G/F 계산 | [입력] | [입력] % |
| B | [입력] | Frustum Culling | 평면 추출, Local/World AABB, positive vertex, main pass 객체 제외와 관련 통계 | [입력] | [입력] % |
| C | [입력] | Shadow Mapping | Light-space 행렬, depth array/FBO, 광원별 depth pass, 깊이 비교·bias·PCF 경로 | [입력] | [입력] % |

측정 UI·CSV 도구와 통합 검증의 개인별 실제 작성자는 별도로 확인한다. 위 표는 사용자에게 확인받은 담당 기능을 기준으로 정리하였으며, 분석되지 않은 세부 저작자를 새로 배정하지 않는다.

### 5.2 Git 이력의 활용 범위

현재 로컬 이력에는 `unknown` 작성자의 최초 커밋 한 건만 확인된다. 기능별 구현이 하나의 커밋에 함께 포함되어 있고 이후 로컬 변경도 존재하므로 커밋 수로 개인 기여도를 나눌 수 없다. 기여도는 구현 난도·범위·통합과 디버깅·실험·문서 및 발표 업무를 함께 검토하여 팀 합의로 작성하고 최종 합계를 확인한다.

## 6장 프로젝트를 통해 배운 점 및 아쉬운 점

### 6.1 그래픽스 이론의 실제 적용

이 프로젝트는 좌표 변환과 반사 모델이 분리된 이론 항목이면서 동시에 하나의 실행 경로에서 연결된다는 점을 보여 준다. 로컬 정점이 모델 행렬로 월드 위치가 된 뒤 카메라의 PV로 투영되며, 같은 월드 위치가 광원의 PV로도 변환되어 그림자 비교에 사용된다. 조명식의 N·L, N·V가 의미를 가지려면 위치와 방향·법선이 같은 공간에 있어야 한다.

비균일 스케일에서의 역전치 법선 변환, GLM의 열 우선 인덱싱과 Frustum 행 재구성, 광원 방향과 up 벡터의 평행 문제는 행렬의 의미를 이해해야 해결할 수 있는 사례이다. 모델 원점과 형상 중심이 달라 Transform.position만으로 배치를 해석할 수 없다는 점도 좌표계 관리의 중요성을 나타낸다.

### 6.2 Shader와 재질 표현에 대한 이해

Phong에서 PBR로 확장하면서 색 텍스처와 반사 파라미터의 역할을 구분하였다. Albedo는 표면의 기저 색을 제공하고 metallic은 난반사·정반사의 비중과 정반사색을 바꾸며 roughness는 미세면 분포와 하이라이트 폭을 바꾼다. GGX의 D, Smith 근사의 G, Fresnel의 F를 각각 구현하면 단순 지수 하이라이트보다 재질 의미에 대응하는 설명이 가능하다.

동시에 PBR이라는 이름만으로 물리적 완전성을 주장할 수 없다는 점을 확인한다. 현재의 고정 ambient, 수동 gamma 근사, map 비활성화, IBL 부재는 결과의 해석 범위를 제한한다. Shader에 sampler나 Material 필드가 존재하는 것과 실제로 리소스를 바인딩하여 실행하는 것은 다르므로 CPU→uniform→Shader의 전체 데이터 흐름을 추적해야 한다.

### 6.3 품질과 성능 사이의 관계

Shadow Mapping은 광원 시점 렌더링을 추가하여 차폐를 표현하고, PCF는 fragment마다 여러 depth 비교를 수행하여 경계를 완화한다. 반면 Frustum Culling은 CPU 검사를 추가해 main pass의 draw를 줄인다. 두 기능은 서로 다른 비용을 변경하므로 카메라 컬링이 shadow 비용까지 줄인다고 가정할 수 없다.

객체 수, submesh draw 수, shadow 객체-pass, 전체 프레임 시간이 각각 다른 통계라는 점도 중요하다. Draw Call이 감소하더라도 프레임 시간 개선 정도는 실제 병목에 따라 달라진다. 독립 GPU query나 CPU 구간 timer 없이 특정 단계의 비용을 전체 프레임 차이에서 단정하지 않는 측정 태도가 필요하다.

### 6.4 기술적 문제와 현재 대응

**표 6-1 코드와 작업 기록에서 확인한 문제 및 대응**

| 문제 | 현재 대응 | 남은 점검 사항 |
| --- | --- | --- |
| 비균일 스케일로 법선 방향 왜곡 | Vertex Shader의 inverse-transpose | 0 스케일 등 특이행렬 예외 처리 |
| 수직 Spotlight의 lookAt 기저 퇴화 | 방향과 up 평행 시 up 전환 | 더 일반적인 방향 입력 검증 |
| 자기 그림자·접촉 그림자 이격 | Polygon offset과 각도 기반 bias, UI 조절 | 장면별 최적 bias 및 depth 범위 |
| UI 조작 중 카메라 이동 | 커서 캡처와 ImGui 입력 점유 분리 | 입력 장치별 사용성 검증 |
| 측정 중 조건 변경 | 입력·조명 고정, resize/focus 상실 시 취소 | CSV에 카메라·전체 광원 상태까지 저장 |
| 폴더 이동 후 리소스 누락·개발 DLL 의존 | 실행 파일 기준 경로, Release 정적 runtime, 설치 규칙 | 최종 팀원 PC에서 GPU driver와 배포본 재검증 |
| 모델 원점이 중심과 다름 | 원본 정점에 배치 Transform 적용, 실제 경계 사용 | authoring 원점과 배치 정보 정규화 |
| 재질색 예상보다 강한 감쇠 가능 | 현재 textureTint×materialTint 경로를 문서화 | 중복 tint를 의도한 것인지 검토 |

위 항목은 모두 같은 개발 단계의 실험 기록이 존재한다는 의미가 아니다. 수식·처리 구조는 현재 소스에서, 경로·DLL 문제는 프로젝트 작업 기록과 현재 배포 코드에서 확인하였다.

### 6.5 현재 한계와 향후 개선 방향

Normal Mapping을 구현하려면 tangent와 handedness, TBN, 법선 맵 로딩·바인딩, UV/Y 규약 검증을 함께 추가해야 한다. IBL을 도입하려면 환경 입력과 diffuse irradiance·roughness별 prefilter·BRDF LUT를 구성하고 현재 ambient 근사를 재검토해야 한다. 두 기능은 현재 성과에 포함하지 않고 후속 과제로 남긴다.

현재 일반 표면 출력은 알파 1이며 유리의 투과·굴절이 없다. 더 정교한 재질 비교에는 같은 형상·색을 고정한 parameter sweep과 직물·유리 전용 모델이 필요하다. Phong/PBR 간 비교의 일관성을 높이려면 선형 색 공간·노출·tone mapping을 정리하고, 현재 수동 gamma와 향후 sRGB 자동 변환이 중복되지 않도록 해야 한다.

Shadow Mapping의 고정 near/far, 1024 해상도, 매 프레임 전체 재생성은 품질과 비용을 제한한다. 향후에는 광원 Frustum별 후보 선별, dirty 상태 기반 갱신, alpha-cutout 대응 등을 검토할 수 있다. `ShadowMap::initialize()`는 FBO 완전성 결과를 반환하지만 Renderer가 이를 확인하지 않으므로 초기화 실패 처리를 보강할 여지도 있다.

Frustum Culling은 객체 전체를 검사하며 submesh·occlusion·계층 공간 구조는 사용하지 않는다. 정적 객체의 World AABB 캐시나 BVH 등으로 CPU 비용을 줄일 수 있지만, 현재 크기의 장면에 실제 이득이 있는지는 별도 측정이 필요하다. 측정에는 GPU timer query와 CPU 컬링 구간 timer를 추가하고, 동일 조건 반복과 시점 기록을 강화하는 방향이 적절하다.

### 6.6 제출 전 확인 사항과 문서 리소스

**표 6-2 사용자 확인이 필요한 제출 정보**

| 항목 | 현재 상태와 필요한 작업 |
| --- | --- |
| 팀원 실명·학번 | A/B/C 역할은 반영하였다. 실명·학번은 입력한다. |
| 기여도·문서·발표 분담 | 팀 합의로 입력한다. 수치를 추정하지 않았다. |
| 벤치마크 결과·환경 | 사용자 요청으로 비워 두었다. 표 4-1~4-4와 그림 4-7~4-10을 작성한다. |
| 실행 스크린샷 | 그림 4-1~4-6의 촬영 조건에 맞춰 삽입한다. |
| Normal Mapping 요구 충족 | 현재 미구현이다. 과목에서 필수 항목인지 확인하고 제출 범위를 결정한다. |
| 최종 커밋 | 현재 로컬 변경을 포함하는 최종 커밋과 보고서의 소스 manifest를 맞춘다. |
| 추가 원본 과제 요구사항 | 제공된 6개 장과 기술 요구사항을 반영하였다. 별도 공식 과제 공지가 있으면 대조한다. |
| 에셋·라이브러리 출처 | 포함 라이브러리 저작권 고지와 모델 사용 조건을 최종 확인한다. |

문서 리소스는 다음과 같다. Diagram은 SVG와 PNG를 함께 제공하므로 Markdown에서는 벡터를, Word 변환에서는 필요에 따라 PNG를 사용한다. LaTeX 수식은 수식 변환을 지원하는 도구에서 변환하고, 미지원 도구에서는 수식을 직접 다시 입력하거나 수식 이미지로 렌더링한 후 검토한다.

```text
docs/
├── TECHNICAL_REPORT.md
├── REVIEW_ITEMS.md
├── VALIDATION.md
├── scripts/
│   ├── build_diagrams.py
│   └── validate_report.py
└── assets/
    ├── source_manifest.json
    ├── diagrams/       # 구조도 6종, SVG와 PNG
    ├── charts/         # 그래프 작성 지침과 빈 CSV 양식
    └── screenshots/    # 실행 화면 촬영 지침
```

### 6.7 구현 근거와 이론 참고 자료

현재 구현의 일차 근거는 [Renderer](../src/rendering/Renderer.cpp), [ShadowMap](../src/rendering/ShadowMap.cpp), [Frustum](../src/scene/Frustum.cpp), [basic.vert](../shaders/basic.vert), [basic.frag](../shaders/basic.frag), [Model](../src/scene/Model.cpp), [ExhibitionBuilder](../src/scene/ExhibitionBuilder.cpp), [CullingBenchmark](../src/rendering/CullingBenchmark.cpp), [PerformancePanel](../src/ui/PerformancePanel.cpp)이다. 각 절의 수식은 이 소스의 clamp·epsilon·상수·분기까지 반영하였다.

이론 참고 자료는 다음과 같다. 원문의 범용 알고리즘을 해당 논문의 모든 기능이 구현된 근거로 사용하지 않는다.

1. Khronos Group, [OpenGL 3.3 Core Profile Specification](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf), 2010. 좌표·래스터화·depth·framebuffer 동작의 기준으로 참고하였다.
2. Khronos Group, [OpenGL Shading Language 3.30 Specification](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf), 2010. Shader 입력·출력과 언어 동작의 기준으로 참고하였다.
3. R. L. Cook and K. E. Torrance, [A Reflectance Model for Computer Graphics](https://www.graphics.cornell.edu/~westin/consortium-home/cook-tog.pdf), ACM Transactions on Graphics 1(1), pp. 7–24, 1982. 미세면 반사 모델의 배경으로 참고하였다.
4. B. Walter, S. R. Marschner, H. Li and K. E. Torrance, [Microfacet Models for Refraction through Rough Surfaces](https://www.graphics.cornell.edu/~bjw/microfacetbsdf.pdf), EGSR, 2007. GGX 분포의 배경으로 참고하였다. 이 논문의 굴절 구현은 현재 프로젝트에 포함되지 않는다.

기존 학습 문서의 오래된 절대 경로·프레임 통계·모델 경계 설명과 현재 소스가 다른 부분은 현재 코드에 맞춰 기술하였다. 문서 검증 내역은 [VALIDATION.md](VALIDATION.md), 추가 입력 항목은 [REVIEW_ITEMS.md](REVIEW_ITEMS.md)에 보관한다.
