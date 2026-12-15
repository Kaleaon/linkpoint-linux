/* Mirror cycle 628: Android PR #549 (merge
 * 0a17ce48ccac7998d80c49af864cbc4cf469cc62, head
 * 829014612aeb40e7c8ae4283316baaf8e745f884, base
 * a6065da315cb75387a526aff4abe1f833c416ad8, 7f
 * +374/-62) "Fix Filament handle lifecycles and
 * camera FOV reset on surface resize", translated
 * to Linux desktop parameters (C++ Qt6, Filament
 * Vulkan, mouse/keyboard, resizable multi-window).
 * Qt-free contract; Qt/Filament wiring + base linux
 * .so U-66 pending, labelled, never faked.
 * Credits: c575 retired-skybox (destroyRetired,
 * not at install), refraction resize unbind steps,
 * c525 camera-bookmark (closed; stale owed lines
 * in later STATE entries do not reopen it).
 *
 * D-C628-1: single skybox owner. Reflections
 * manager owns the world skybox (initial flat ->
 * cubemap -> uninstalled flat); renderer keeps NO
 * second skybox field. activeSkybox is the only
 * read; flat setColor goes through it and only
 * while no cubemap is installed.
 * D-C628-2: attach gating. update/pollAndInstall/
 * uninstall take attachToScene (default true);
 * caller passes !studioBackdrop.overridesWorldSky
 * so 1 Hz env updates / dynamic-sky toggles never
 * overwrite an active Studio backdrop. Ownership
 * still transfers and the old skybox is destroyed
 * after the new one is adopted (and attached when
 * allowed); retired texture waits for consumers
 * (water/IBL) via destroyRetired (c575).
 * D-C628-3: studio transitions. Leaving studio:
 * scene.skybox = activeSkybox BEFORE destroying
 * the previous studio skybox. Renderer destroy:
 * scene.skybox = null BEFORE destroying the
 * studio skybox. Scene never points at a
 * destroyed handle, never skybox-less mid-swap
 * except the deliberate final teardown null.
 * D-C628-4: refraction detach. destroyTarget
 * sets view.renderTarget = null FIRST, then
 * destroys renderTarget, color, depth (covers
 * resize and destroy); idempotent, handles
 * nulled, order recorded.
 * D-C628-5: water swap-before-destroy. Wall and
 * surface geometry: allocate/upload replacement,
 * rebind via setGeometryAt, adopt references +
 * positions, THEN destroy old buffers. On
 * allocation/rebind failure the NEW buffers are
 * destroyed, the old stay bound and valid, the
 * error propagates. buildBuffers cleans up the
 * partially built pair (ib then vb) on failure.
 * D-C628-6: FOV on resize. surfaceChanged applies
 * the CURRENT fovDegrees (never hardcoded 60),
 * aspect = width / max(height,1), and sets
 * lastAppliedFov = currentFov immediately so
 * doFrame stays in sync; custom FOV survives
 * Qt window resizes / monitor moves.
 *
 * Defects in origin, NOT copied:
 * (1) rebuildGeometry with no renderable instance
 *     updated positions but kept stale buffers
 *     (positions/buffers diverge); here a missing
 *     instance DEFERS: nothing adopted, nothing
 *     destroyed, pending flag set for retry.
 * (2) syncWall likewise adopted/destroyed with
 *     instance 0 without rebinding; deferred here.
 * (3) buildBuffers built vb outside the try, so a
 *     build() throw leaked it; cleanup covers
 *     every stage here.
 * (4) surfaceChanged propagated non-finite /
 *     out-of-range FOV and zero/negative sizes;
 *     here FOV is sanitized to [10,150] (default
 *     60) and non-positive sizes are ignored.
 * (5) uninstall destroyed the old cubemap texture
 *     immediately while install retires it for
 *     consumers; here uninstall retires it the
 *     same way, flushed by destroyRetired.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace linkpoint::filamentlifecycle {

inline constexpr int kPr = 549;
inline constexpr const char* kMergeSha =
    "0a17ce48ccac7998d80c49af864cbc4cf469cc62";
inline constexpr double kDefaultFovDegrees = 60.0;
inline constexpr double kMinFovDegrees = 10.0;
inline constexpr double kMaxFovDegrees = 150.0;

/* D-C628-1..3: single-owner world skybox. Handles
 * are opaque ids (0 = none) in this contract. */
struct SkyboxOwner {
  int activeSkybox = 0;      // owned world skybox
  int sceneSkybox = 0;       // what scene points at
  int studioSkybox = 0;      // backdrop override
  bool cubemapInstalled = false;
  int texture = 0;           // owned cubemap texture
  int retiredTexture = 0;
  std::vector<int> destroyed;
  std::vector<std::string> order;
  bool wasDestroyed(int id) const {
    return std::find(destroyed.begin(), destroyed.end(),
                     id) != destroyed.end();
  }
  void destroy(int id, const char* what) {
    if (!id) return;
    destroyed.push_back(id);
    order.push_back(std::string("destroy:") + what);
  }
  /* Initial flat skybox handed straight to owner. */
  void init(int flat) {
    activeSkybox = flat;
    sceneSkybox = flat;
    cubemapInstalled = false;
    texture = 0;
    order.push_back("attach:active");
  }
  bool studioOverrides() const { return studioSkybox != 0; }
  bool attachAllowed() const { return !studioOverrides(); }
  /* Cubemap install (pollAndInstall/update). */
  void installCubemap(int skybox, int texture,
                      bool attachToScene) {
    int old = activeSkybox;
    activeSkybox = skybox;
    cubemapInstalled = true;
    if (attachToScene) {
      sceneSkybox = skybox;
      order.push_back("attach:active");
    } else {
      order.push_back("attach:skipped-studio");
    }
    destroy(old, "old-skybox");
    if (retiredTexture) destroy(retiredTexture, "retired-tex");
    retiredTexture = this->texture;  // old, for consumers
    this->texture = texture;
  }
  /* Flag-off uninstall: fresh flat skybox. */
  void uninstallToFlat(int flat, bool attachToScene) {
    int old = activeSkybox;
    activeSkybox = flat;
    cubemapInstalled = false;
    if (attachToScene) {
      sceneSkybox = flat;
      order.push_back("attach:active");
    } else {
      order.push_back("attach:skipped-studio");
    }
    destroy(old, "old-skybox");
    /* Defect (5) fixed: retire, do not destroy yet. */
    if (retiredTexture) destroy(retiredTexture, "retired-tex");
    retiredTexture = texture;  // retire, flush later
    texture = 0;
  }
  void destroyRetired() {
    destroy(retiredTexture, "retired-tex");
    retiredTexture = 0;
  }
  /* Flat colour only while no cubemap installed. */
  int flatColorTarget() const {
    return cubemapInstalled ? 0 : activeSkybox;
  }
  void enterStudio(int studio) {
    studioSkybox = studio;
    sceneSkybox = studio;
    order.push_back("attach:studio");
  }
  /* Restore world skybox BEFORE destroying studio. */
  void leaveStudio() {
    int prev = studioSkybox;
    studioSkybox = 0;
    sceneSkybox = activeSkybox;
    order.push_back("attach:active");
    destroy(prev, "studio-skybox");
  }
  /* Teardown: null scene BEFORE destroying studio. */
  void destroyAll() {
    sceneSkybox = 0;
    order.push_back("attach:null");
    destroy(studioSkybox, "studio-skybox");
    studioSkybox = 0;
    destroy(activeSkybox, "active-skybox");
    activeSkybox = 0;
    destroyRetired();
  }
  bool sceneDangling() const {
    return sceneSkybox != 0 && wasDestroyed(sceneSkybox);
  }
};

/* D-C628-4: refraction target detach ordering. */
struct RefractionTarget {
  int viewRenderTarget = 0;
  int renderTarget = 0, colorTexture = 0, depthTexture = 0;
  std::vector<std::string> order;
  void create(int rt, int color, int depth) {
    renderTarget = rt; colorTexture = color;
    depthTexture = depth; viewRenderTarget = rt;
    order.push_back("attach:view");
  }
  void destroyTarget() {
    viewRenderTarget = 0;            // detach FIRST
    order.push_back("detach:view");
    if (renderTarget) order.push_back("destroy:rt");
    renderTarget = 0;
    if (colorTexture) order.push_back("destroy:color");
    colorTexture = 0;
    if (depthTexture) order.push_back("destroy:depth");
    depthTexture = 0;
  }
  void resize(int rt, int color, int depth) {
    destroyTarget();
    create(rt, color, depth);
  }
  bool empty() const {
    return !viewRenderTarget && !renderTarget &&
           !colorTexture && !depthTexture;
  }
};

/* D-C628-5: swap-before-destroy GPU buffers. */
enum class FailStage { None, AllocVb, AllocIb, Upload, Rebind };
struct BufferPair {
  int vb = 0, ib = 0;
  int boundVb = 0, boundIb = 0;   // geometry binding
  int positionsVersion = 0;
  bool pendingRetry = false;
  std::vector<int> destroyed;
  std::vector<std::string> order;
  bool wasDestroyed(int id) const {
    return std::find(destroyed.begin(), destroyed.end(),
                     id) != destroyed.end();
  }
  /* Returns false on failure (error propagates in
   * the shell); old pair stays bound and valid. */
  bool rebuild(int newVb, int newIb, int newVersion,
               bool hasInstance, FailStage fail) {
    if (!hasInstance) {          // defects (1)(2)
      pendingRetry = true;
      order.push_back("defer:no-instance");
      return false;
    }
    if (fail == FailStage::AllocVb) {
      order.push_back("fail:alloc-vb");
      return false;              // nothing to clean
    }
    if (fail == FailStage::AllocIb ||
        fail == FailStage::Upload) {
      /* Partial pair cleanup: ib (if built) then vb;
       * covers vb build throw too (defect 3). */
      if (fail == FailStage::Upload) {
        destroyed.push_back(newIb);
        order.push_back("destroy:new-ib");
      }
      destroyed.push_back(newVb);
      order.push_back("destroy:new-vb");
      return false;
    }
    order.push_back("alloc:new");
    if (fail == FailStage::Rebind) {
      destroyed.push_back(newVb);
      destroyed.push_back(newIb);
      order.push_back("destroy:new-pair");
      return false;              // old stays bound
    }
    boundVb = newVb; boundIb = newIb;   // rebind first
    order.push_back("rebind:new");
    int oldVb = vb, oldIb = ib;
    vb = newVb; ib = newIb;             // adopt
    positionsVersion = newVersion;
    pendingRetry = false;
    if (oldVb) { destroyed.push_back(oldVb);
                 order.push_back("destroy:old-vb"); }
    if (oldIb) { destroyed.push_back(oldIb);
                 order.push_back("destroy:old-ib"); }
    return true;
  }
  bool boundValid() const {
    return boundVb == vb && boundIb == ib &&
           !wasDestroyed(vb) && !wasDestroyed(ib);
  }
};

/* D-C628-6: FOV preserved across surface resize. */
inline double sanitizeFov(double fov) {
  return std::isfinite(fov)
      ? std::min(std::max(fov, kMinFovDegrees),
                 kMaxFovDegrees)
      : kDefaultFovDegrees;
}
struct CameraProjection {
  double fovDegrees = kDefaultFovDegrees;
  double lastAppliedFov = kDefaultFovDegrees;
  double aspect = 1.0;
  int viewportWidth = 0, viewportHeight = 0;
  /* Returns applied FOV, or -1 if size ignored. */
  double surfaceChanged(int width, int height) {
    if (width <= 0 || height <= 0) return -1.0;
    viewportWidth = width;
    viewportHeight = height;
    aspect = (double)width / std::max(height, 1);
    double currentFov = sanitizeFov(fovDegrees);
    fovDegrees = currentFov;
    lastAppliedFov = currentFov;  // doFrame in sync
    return currentFov;
  }
  bool doFrameNeedsReapply() const {
    return sanitizeFov(fovDegrees) != lastAppliedFov;
  }
};

inline bool filamentLifecycle628Ok() {
  SkyboxOwner s; s.init(1);
  s.enterStudio(9);
  s.installCubemap(2, 20, s.attachAllowed());
  bool a = s.activeSkybox == 2 && s.sceneSkybox == 9 &&
           s.wasDestroyed(1) && !s.sceneDangling();
  s.leaveStudio();
  bool b = s.sceneSkybox == 2 && s.wasDestroyed(9);
  RefractionTarget r; r.create(3, 4, 5); r.destroyTarget();
  bool c = r.empty() && r.order.size() >= 4 &&
           r.order[1] == "detach:view";
  BufferPair p; p.vb = p.boundVb = 10; p.ib = p.boundIb = 11;
  bool d = p.rebuild(12, 13, 2, true, FailStage::None) &&
           p.boundValid() && p.wasDestroyed(10);
  CameraProjection cam; cam.fovDegrees = 85.0;
  bool e = cam.surfaceChanged(1920, 1080) == 85.0 &&
           cam.lastAppliedFov == 85.0 &&
           !cam.doFrameNeedsReapply();
  return a && b && c && d && e;
}

}  // namespace linkpoint::filamentlifecycle
