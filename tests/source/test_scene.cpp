#include <cmath>
#include <limits>
#include <string>

#include "domkrat3d/assets/mesh_factory.hpp"
#include "domkrat3d/scene/camera.hpp"
#include "domkrat3d/scene/camera_cutscene.hpp"
#include "domkrat3d/scene/camera_rig.hpp"
#include "domkrat3d/scene/culling.hpp"
#include "domkrat3d/scene/scene.hpp"
#include "support/test_framework.hpp"

using namespace dk;

namespace {

struct SceneFixture {
    MeshLibrary library{make_standard_library()};
    Scene scene{};

    SceneFixture() {
        scene.camera.position = {0.0F, 3.0F, 8.0F};
        scene.camera.target = {0.0F, 1.0F, 0.0F};
        scene.camera.fov_y_degrees = 60.0F;
        scene.fog.start = 10.0F;
        scene.fog.end = 50.0F;
        const auto box = library.find("box");
        DK_REQUIRE(box.has_value());
        DK_REQUIRE(scene.validate(library));
        scene.add_instance({*box, Transform::from_position({0.0F, 1.0F, 0.0F}), Material::lit()});
    }
};

auto validate_error(const Scene& scene, const MeshLibrary& library) -> std::string {
    std::string error;
    const bool valid = scene.validate(library, &error);
    DK_REQUIRE(!valid);
    DK_REQUIRE(!error.empty());
    return error;
}

}  // namespace

DK_TEST_CASE(scene_camera_basics) {
    Camera camera;
    camera.position = {0.0F, 0.0F, 5.0F};
    camera.target = {0.0F, 0.0F, 0.0F};
    DK_REQUIRE_NEAR(camera.forward().z, -1.0, 1.0e-5);
    DK_REQUIRE_NEAR(camera.right().x, 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(camera.view().transform_point({0.0F, 0.0F, 0.0F}).z, -5.0, 1.0e-5);

    camera.roll_degrees = 30.0F;
    DK_REQUIRE(std::isfinite(camera.view().determinant()));
    camera.roll_degrees = 0.0F;

    camera.fov_y_degrees = 0.0F;
    camera.near_plane = -1.0F;
    camera.far_plane = 0.0F;
    DK_REQUIRE(std::isfinite(camera.projection(0.0F).m[0]));
    DK_REQUIRE_NEAR(camera.aspect_safe(1.5F), 1.5, 1.0e-5);
    DK_REQUIRE_EQ(camera.aspect_safe(0.0F), 1.0F);
    DK_REQUIRE(std::isfinite(camera.view_projection(0.0F).m[0]));

    Camera degenerate;
    degenerate.position = {1.0F, 1.0F, 1.0F};
    degenerate.target = {1.0F, 1.0F, 1.0F};
    DK_REQUIRE_EQ(degenerate.forward(), (Vec3{0.0F, 0.0F, -1.0F}));

    Camera up_parallel;
    up_parallel.position = {0.0F, 0.0F, 2.0F};
    up_parallel.target = {0.0F, 0.0F, 0.0F};
    up_parallel.up = {0.0F, 0.0F, 1.0F};
    DK_REQUIRE(std::isfinite(up_parallel.right().x));
}

DK_TEST_CASE(scene_camera_rig) {
    CameraRig rig;
    rig.reset({0.0F, 0.0F, 0.0F}, 0.0F);
    DK_REQUIRE_NEAR(rig.yaw(), 0.0, 1.0e-5);
    DK_REQUIRE(rig.camera().position.z > 0.0F);
    DK_REQUIRE_NEAR(rig.fov(), 58.0, 1.0e-5);

    rig.update(0.016F, {0.0F, 0.0F, 0.0F}, {300.0F, 0.0F}, false, true, {});
    DK_REQUIRE(rig.yaw() > 0.0F);
    rig.update(0.016F, {0.0F, 0.0F, 0.0F}, {0.0F, 10000.0F}, false, true, {});
    DK_REQUIRE(rig.pitch() <= 0.85F);
    DK_REQUIRE(rig.pitch() >= -0.15F);

    rig.reset({0.0F, 0.0F, 0.0F}, 100.0F);
    DK_REQUIRE(std::abs(rig.yaw()) <= kPi + 1.0e-5F);

    for (int index = 0; index < 120; ++index) {
        rig.update(0.016F, {0.0F, 0.0F, 0.0F}, {}, true, true, {0.0F, 0.0F, -4.0F});
    }
    DK_REQUIRE_NEAR(rig.fov(), 68.0, 0.5);
    DK_REQUIRE(rig.camera().position.y >= 0.65F);

    rig.add_trauma(0.6F);
    DK_REQUIRE(rig.trauma() > 0.5F);
    rig.add_trauma(10.0F);
    DK_REQUIRE_EQ(rig.trauma(), 1.0F);
    const Vec3 before = rig.camera().position;
    rig.update(0.016F, {0.0F, 0.0F, 0.0F}, {}, false, false, {});
    DK_REQUIRE(length(rig.camera().position - before) >= 0.0F);
    for (int index = 0; index < 200; ++index) {
        rig.update(0.05F, {0.0F, 0.0F, 0.0F}, {}, false, true, {});
    }
    DK_REQUIRE(rig.trauma() <= 1.0e-5F);
    DK_REQUIRE_NEAR(rig.fov(), 58.0, 0.5);

    rig.update(-1.0F, {0.0F, 0.0F, 0.0F}, {}, false, true, {});
    rig.update(std::numeric_limits<f32>::quiet_NaN(), {0.0F, 0.0F, 0.0F}, {}, false, true, {});
    DK_REQUIRE(std::isfinite(rig.camera().position.x));
    DK_REQUIRE(std::isfinite(rig.camera().roll_degrees));

    rig.reset({0.0F, -10.0F, 0.0F}, 0.0F);
    rig.update(0.1F, {0.0F, 0.0F, 0.0F}, {}, false, true, {});
    DK_REQUIRE(rig.camera().position.y >= 0.65F);
}

DK_TEST_CASE(scene_validation_ok_and_errors) {
    SceneFixture fixture;
    DK_REQUIRE(fixture.scene.validate(fixture.library, nullptr));
    std::string error = "dirty";
    DK_REQUIRE(fixture.scene.validate(fixture.library, &error));
    DK_REQUIRE(error.empty());

    Scene broken = fixture.scene;
    broken.camera.position.x = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.camera.target = broken.camera.position;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.camera.fov_y_degrees = 180.0F;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.camera.near_plane = 0.0F;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.camera.far_plane = -1.0F;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.camera.roll_degrees = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.fog.end = broken.fog.start;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.fog.color.r = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.sun.direction = {};
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.sun.intensity = -1.0F;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.sun.color.g = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.light_count = kMaxPointLights + 1U;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.light_count = 1U;
    broken.lights[0] = PointLight{};
    broken.lights[0].radius = 0.0F;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.light_count = 1U;
    broken.lights[0] = PointLight{};
    broken.lights[0].intensity = -1.0F;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.light_count = 1U;
    broken.lights[0] = PointLight{};
    broken.lights[0].position.x = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.light_count = 1U;
    broken.lights[0] = PointLight{};
    broken.lights[0].color.a = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.instances[0].mesh = 999U;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.instances[0].transform.position.y = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.instances[0].transform.rotation.w = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.instances[0].transform.scale.y = 0.0F;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.instances[0].material.tint.a = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.instances[0].material.uv_scale = 0.0F;
    validate_error(broken, fixture.library);

    broken = fixture.scene;
    broken.instances[0].material.emissive = std::numeric_limits<f32>::quiet_NaN();
    validate_error(broken, fixture.library);
}

DK_TEST_CASE(scene_lights_and_clear) {
    Scene scene;
    DK_REQUIRE_EQ(scene.light_count, 0U);
    DK_REQUIRE(scene.add_point_light(PointLight{}));
    DK_REQUIRE_EQ(scene.light_count, 1U);
    for (u32 index = 1; index < kMaxPointLights; ++index) {
        DK_REQUIRE(scene.add_point_light(PointLight{}));
    }
    DK_REQUIRE(!scene.add_point_light(PointLight{}));
    DK_REQUIRE_EQ(scene.light_count, kMaxPointLights);

    scene.add_instance({});
    DK_REQUIRE_EQ(scene.instances.size(), 1U);
    scene.clear();
    DK_REQUIRE(scene.instances.empty());
    DK_REQUIRE_EQ(scene.light_count, 0U);
}

DK_TEST_CASE(scene_culling_and_sorting) {
    SceneFixture fixture;
    const MeshId box = *fixture.library.find("box");
    const MeshId octahedron = *fixture.library.find("octahedron");
    const MeshId shadow = *fixture.library.find("shadow");
    const MeshId empty = fixture.library.add("empty", MeshData{});
    fixture.scene.add_instance({box, Transform::from_position({2.0F, 1.0F, 0.0F}), Material::lit()});
    fixture.scene.add_instance({octahedron, Transform::from_position({-2.0F, 1.0F, 0.0F}), Material::lit()});
    fixture.scene.add_instance({box, Transform::from_position({0.0F, 1.0F, 6.0F}), Material::lit()});
    fixture.scene.add_instance({shadow, Transform::from_position({0.0F, 0.02F, 0.0F}), Material::lit()});

    Instance glow{};
    glow.mesh = octahedron;
    glow.transform.position = {0.0F, 1.0F, 2.0F};
    glow.material = Material::glow({1.0F, 0.0F, 0.0F, 1.0F});
    glow.material.alpha_blend = true;
    fixture.scene.add_instance(glow);
    Instance second_glow = glow;
    second_glow.transform.position = {0.0F, 1.0F, -3.0F};
    second_glow.material.alpha_blend = true;
    fixture.scene.add_instance(second_glow);
    fixture.scene.add_instance({empty, Transform::from_position({0.0F, 1.0F, 0.0F}), Material::lit()});
    fixture.scene.add_instance({box, Transform::from_position({0.0F, 1.0F, 100.0F}), Material::lit()});
    fixture.scene.add_instance({999U, Transform::from_position({0.0F, 1.0F, 0.0F}), Material::lit()});

    DrawList list;
    list.reserve(16);
    const CullStats stats = build_draw_list(fixture.scene, fixture.library, 16.0F / 9.0F, list);
    DK_REQUIRE_EQ(stats.instances, 10U);
    DK_REQUIRE(stats.visible >= 4U);
    DK_REQUIRE(stats.culled >= 3U);
    DK_REQUIRE(stats.triangles > 0U);
    DK_REQUIRE_EQ(list.stats.instances, stats.instances);
    DK_REQUIRE(!list.opaque.empty());
    DK_REQUIRE_EQ(list.alpha.size(), 2U);
    for (usize index = 1; index < list.opaque.size(); ++index) {
        DK_REQUIRE(list.opaque[index - 1U].mesh <= list.opaque[index].mesh);
    }
    DK_REQUIRE(list.alpha[0].distance > 0.0F);
    DK_REQUIRE(list.alpha[0].distance >= list.alpha[1].distance);

    list.clear();
    DK_REQUIRE(list.opaque.empty());
    DK_REQUIRE(list.alpha.empty());
    DK_REQUIRE_EQ(list.stats.instances, 0U);

    DrawList empty_list;
    static_cast<void>(build_draw_list(Scene{}, fixture.library, 1.0F, empty_list));
    DK_REQUIRE(empty_list.opaque.empty());
}


DK_TEST_CASE(scene_sky_zenith_validation) {
    SceneFixture fixture;
    fixture.scene.sky_zenith = {std::numeric_limits<f32>::quiet_NaN(), 0.0F, 0.0F, 1.0F};
    std::string error;
    DK_REQUIRE(!fixture.scene.validate(fixture.library, &error));
    DK_REQUIRE(error.find("sky zenith") != std::string::npos);
}

DK_TEST_CASE(scene_camera_cutscene) {
    CameraCutscene from_vector({{2.0F, {0.0F, 0.0F, 2.0F}, {0.0F, 0.0F, 0.0F}, 50.0F},
                                {0.0F, {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F}, 60.0F}});
    DK_REQUIRE_EQ(from_vector.keyframes().front().time, 0.0F);
    DK_REQUIRE_EQ(from_vector.sample(0.0F).fov_y_degrees, 60.0F);

    CameraCutscene empty;
    DK_REQUIRE(empty.empty());
    DK_REQUIRE_EQ(empty.duration(), 0.0F);
    const Camera fallback = empty.sample(1.0F);
    DK_REQUIRE_EQ(fallback.fov_y_degrees, 58.0F);

    CameraCutscene cutscene;
    cutscene.add({2.0F, {0.0F, 0.0F, 10.0F}, {0.0F, 1.0F, 0.0F}, 60.0F});
    cutscene.add({0.0F, {10.0F, 2.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, 50.0F});
    DK_REQUIRE(!cutscene.empty());
    DK_REQUIRE_EQ(cutscene.keyframes().size(), 2U);
    DK_REQUIRE_EQ(cutscene.duration(), 2.0F);

    const Camera start = cutscene.sample(-1.0F);
    DK_REQUIRE_EQ(start.position.x, 10.0F);
    DK_REQUIRE_EQ(start.fov_y_degrees, 50.0F);
    const Camera middle = cutscene.sample(1.0F);
    DK_REQUIRE(middle.position.x > 0.0F);
    DK_REQUIRE(middle.position.x < 10.0F);
    DK_REQUIRE_NEAR(middle.fov_y_degrees, 55.0, 1.0e-4);
    const Camera end = cutscene.sample(99.0F);
    DK_REQUIRE_EQ(end.position.z, 10.0F);
    DK_REQUIRE_EQ(end.fov_y_degrees, 60.0F);
    const Camera nan_sample = cutscene.sample(std::numeric_limits<f32>::quiet_NaN());
    DK_REQUIRE_EQ(nan_sample.position.x, 10.0F);

    CameraCutscene single;
    single.add({0.0F, {1.0F, 2.0F, 3.0F}, {0.0F, 0.0F, 0.0F}, 45.0F});
    DK_REQUIRE_EQ(single.sample(0.0F).position.y, 2.0F);
    DK_REQUIRE_EQ(single.sample(5.0F).position.y, 2.0F);
    single.clear();
    DK_REQUIRE(single.empty());
}

DK_TEST_CASE(scene_camera_settings) {
    CameraRig rig;
    rig.reset({0.0F, 0.0F, 0.0F}, 0.0F);
    const f32 start_distance = rig.distance();
    rig.zoom(100.0F);
    DK_REQUIRE(rig.distance() < start_distance);
    DK_REQUIRE(rig.distance() >= 3.0F);
    rig.zoom(-100.0F);
    DK_REQUIRE(rig.distance() <= 10.0F);

    rig.set_distance(7.5F);
    DK_REQUIRE_NEAR(rig.distance(), 7.5, 1.0e-5);
    rig.set_distance(100.0F);
    DK_REQUIRE_EQ(rig.distance(), 10.0F);
    rig.set_distance(-1.0F);
    DK_REQUIRE_EQ(rig.distance(), 3.0F);
    rig.set_distance(std::numeric_limits<f32>::quiet_NaN());
    DK_REQUIRE_EQ(rig.distance(), 3.0F);

    rig.set_fov(70.0F);
    DK_REQUIRE_NEAR(rig.config().fov, 70.0, 1.0e-5);
    rig.set_fov(10.0F);
    DK_REQUIRE_EQ(rig.config().fov, 35.0F);
    rig.set_fov(200.0F);
    DK_REQUIRE_EQ(rig.config().fov, 90.0F);
    rig.set_fov(std::numeric_limits<f32>::quiet_NaN());
    DK_REQUIRE_EQ(rig.config().fov, 90.0F);

    rig.set_sensitivity(0.01F, 0.02F);
    DK_REQUIRE_NEAR(rig.config().yaw_sensitivity, 0.01, 1.0e-6);
    rig.set_sensitivity(-1.0F, 0.0F);
    DK_REQUIRE_NEAR(rig.config().yaw_sensitivity, 0.01, 1.0e-6);

    rig.reset({0.0F, 0.0F, 0.0F}, 0.0F);
    const f32 pitch_before = rig.pitch();
    rig.update(1.0F / 60.0F, {0.0F, 0.0F, 0.0F}, {0.0F, 10.0F}, false, true, {});
    DK_REQUIRE(rig.pitch() > pitch_before);

    rig.set_invert_x(true);
    rig.reset({0.0F, 0.0F, 0.0F}, 0.0F);
    const f32 yaw_before = rig.yaw();
    rig.update(1.0F / 60.0F, {0.0F, 0.0F, 0.0F}, {10.0F, 0.0F}, false, true, {});
    DK_REQUIRE(rig.yaw() < yaw_before);
    rig.set_invert_x(false);

    rig.set_invert_y(true);
    rig.reset({0.0F, 0.0F, 0.0F}, 0.0F);
    const f32 inverted_before = rig.pitch();
    rig.update(1.0F / 60.0F, {0.0F, 0.0F, 0.0F}, {0.0F, 10.0F}, false, true, {});
    DK_REQUIRE(rig.pitch() < inverted_before);

    rig.add_trauma(1.0F);
    DK_REQUIRE(rig.trauma() > 0.0F);
    rig.set_shake_enabled(false);
    DK_REQUIRE_EQ(rig.trauma(), 0.0F);
    rig.set_shake_enabled(true);
    rig.zoom(std::numeric_limits<f32>::quiet_NaN());
    DK_REQUIRE(std::isfinite(rig.distance()));
}
