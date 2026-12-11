#include <cmath>

#include "domkrat3d/core/geometry.hpp"
#include "domkrat3d/scene/camera.hpp"
#include "support/test_framework.hpp"

using namespace dk;

DK_TEST_CASE(geometry_ray_and_plane) {
    const Ray ray{{0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, -1.0F}};
    DK_REQUIRE_EQ(ray.at(5.0F), (Vec3{0.0F, 0.0F, 0.0F}));

    const Plane plane{{0.0F, 1.0F, 0.0F}, -2.0F};
    DK_REQUIRE_NEAR(plane.signed_distance({0.0F, 5.0F, 0.0F}), 3.0, 1.0e-5);
    DK_REQUIRE_NEAR(plane.signed_distance({0.0F, 2.0F, 0.0F}), 0.0, 1.0e-5);

    const auto hit = ray_plane(ray, {{0.0F, 0.0F, 1.0F}, 0.0F});
    DK_REQUIRE(hit.has_value());
    DK_REQUIRE_NEAR(*hit, 5.0, 1.0e-5);

    DK_REQUIRE(!ray_plane(ray, {{0.0F, 0.0F, 1.0F}, -10.0F}).has_value());
    const Ray parallel{{0.0F, 0.0F, 5.0F}, {1.0F, 0.0F, 0.0F}};
    DK_REQUIRE(!ray_plane(parallel, {{0.0F, 0.0F, 1.0F}, 0.0F}).has_value());
}

DK_TEST_CASE(geometry_aabb) {
    const Aabb box{{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}};
    DK_REQUIRE_EQ(box.center(), (Vec3{}));
    DK_REQUIRE_EQ(box.extents(), (Vec3{1.0F, 1.0F, 1.0F}));
    DK_REQUIRE(box.contains({0.0F, 0.0F, 0.0F}));
    DK_REQUIRE(box.contains({1.0F, 1.0F, 1.0F}));
    DK_REQUIRE(!box.contains({1.1F, 0.0F, 0.0F}));
    DK_REQUIRE_NEAR(box.bounding_sphere().radius, std::sqrt(3.0), 1.0e-5);
    DK_REQUIRE_EQ(box.expanded(0.5F).min, (Vec3{-1.5F, -1.5F, -1.5F}));

    const Aabb moved = Aabb::from_center_extents({2.0F, 3.0F, 4.0F}, {1.0F, 1.0F, 1.0F});
    DK_REQUIRE_EQ(moved.min, (Vec3{1.0F, 2.0F, 3.0F}));
    DK_REQUIRE_EQ(moved.max, (Vec3{3.0F, 4.0F, 5.0F}));
    DK_REQUIRE_EQ(closest_point(box, {2.0F, 0.0F, -2.0F}), (Vec3{1.0F, 0.0F, -1.0F}));
    DK_REQUIRE_NEAR(distance_to_aabb(box, {2.0F, 0.0F, 0.0F}), 1.0, 1.0e-5);
    DK_REQUIRE(!ray_aabb({{2.0F, 2.0F, 0.0F}, {-1.0F, 1.0F, 0.0F}}, box).has_value());
    DK_REQUIRE(!ray_aabb({{2.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}}, box).has_value());
}

DK_TEST_CASE(geometry_ray_sphere) {
    const Sphere sphere{{0.0F, 0.0F, 0.0F}, 1.0F};
    const Ray ray{{0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, -1.0F}};
    const auto hit = ray_sphere(ray, sphere);
    DK_REQUIRE(hit.has_value());
    DK_REQUIRE_NEAR(*hit, 4.0, 1.0e-5);

    const Ray inside{{0.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}};
    const auto inside_hit = ray_sphere(inside, sphere);
    DK_REQUIRE(inside_hit.has_value());
    DK_REQUIRE_NEAR(*inside_hit, 1.0, 1.0e-5);

    const Ray miss{{5.0F, 5.0F, 5.0F}, {0.0F, 0.0F, -1.0F}};
    DK_REQUIRE(!ray_sphere(miss, sphere).has_value());
    const Ray behind{{0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, 1.0F}};
    DK_REQUIRE(!ray_sphere(behind, sphere).has_value());
    const Ray stationary{{0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, 0.0F}};
    DK_REQUIRE(!ray_sphere(stationary, sphere).has_value());
}

DK_TEST_CASE(geometry_ray_aabb) {
    const Aabb box{{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}};
    const Ray from_front{{0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, -1.0F}};
    const auto front_hit = ray_aabb(from_front, box);
    DK_REQUIRE(front_hit.has_value());
    DK_REQUIRE_NEAR(*front_hit, 4.0, 1.0e-5);

    const Ray from_inside{{0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, -1.0F}};
    const auto inside_hit = ray_aabb(from_inside, box);
    DK_REQUIRE(inside_hit.has_value());
    DK_REQUIRE_NEAR(*inside_hit, 1.0, 1.0e-5);

    const Ray behind{{0.0F, 0.0F, -5.0F}, {0.0F, 0.0F, -1.0F}};
    DK_REQUIRE(!ray_aabb(behind, box).has_value());

    const Ray parallel_miss{{5.0F, 0.0F, 5.0F}, {0.0F, 0.0F, -1.0F}};
    DK_REQUIRE(!ray_aabb(parallel_miss, box).has_value());

    const Ray parallel_inside{{0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, -1.0F}};
    DK_REQUIRE(ray_aabb(parallel_inside, box).has_value());
}

DK_TEST_CASE(geometry_frustum) {
    Camera camera;
    camera.position = {0.0F, 0.0F, 8.0F};
    camera.target = {0.0F, 0.0F, 0.0F};
    camera.fov_y_degrees = 60.0F;
    camera.near_plane = 0.1F;
    camera.far_plane = 100.0F;
    const Frustum frustum = Frustum::from_view_projection(camera.view_projection(16.0F / 9.0F));

    DK_REQUIRE(frustum.intersects(Sphere{{0.0F, 0.0F, 0.0F}, 0.5F}));
    DK_REQUIRE(frustum.intersects(Aabb{{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}}));
    DK_REQUIRE(!frustum.intersects(Sphere{{0.0F, 0.0F, 40.0F}, 1.0F}));
    DK_REQUIRE(!frustum.intersects(Sphere{{100.0F, 0.0F, 0.0F}, 1.0F}));
    DK_REQUIRE(!frustum.intersects(Aabb{{50.0F, 0.0F, 0.0F}, {60.0F, 1.0F, 1.0F}}));

    const Frustum degenerate = Frustum::from_view_projection(Mat4{});
    DK_REQUIRE(degenerate.intersects(Sphere{{0.0F, 0.0F, 0.0F}, 1.0F}));
    DK_REQUIRE(!degenerate.intersects(Sphere{{0.0F, -10.0F, 0.0F}, 1.0F}));
}
