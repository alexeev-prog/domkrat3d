#include <cmath>

#include "domkrat3d/core/math.hpp"
#include "support/test_framework.hpp"

using namespace dk;

DK_TEST_CASE(math_vec2) {
    const Vec2 a{3.0F, 4.0F};
    const Vec2 b{1.0F, 2.0F};
    DK_REQUIRE_NEAR(length(a), 5.0, 1.0e-5);
    DK_REQUIRE_NEAR(dot(a, b), 11.0, 1.0e-5);
    DK_REQUIRE_EQ((a + b), (Vec2{4.0F, 6.0F}));
    DK_REQUIRE_EQ((a - b), (Vec2{2.0F, 2.0F}));
    DK_REQUIRE_EQ((a * 2.0F), (Vec2{6.0F, 8.0F}));
    DK_REQUIRE_EQ((2.0F * a), (Vec2{6.0F, 8.0F}));
    DK_REQUIRE_EQ((a / 2.0F), (Vec2{1.5F, 2.0F}));
    DK_REQUIRE_EQ((-a), (Vec2{-3.0F, -4.0F}));
    DK_REQUIRE_NEAR(length(normalized(a)), 1.0, 1.0e-5);
    DK_REQUIRE_EQ(normalized(Vec2{}), (Vec2{}));
    DK_REQUIRE_EQ(lerp(Vec2{0.0F, 0.0F}, Vec2{10.0F, 20.0F}, 0.5F), (Vec2{5.0F, 10.0F}));
}

DK_TEST_CASE(math_vec3) {
    const Vec3 x{1.0F, 0.0F, 0.0F};
    const Vec3 y{0.0F, 1.0F, 0.0F};
    DK_REQUIRE_EQ(cross(x, y), (Vec3{0.0F, 0.0F, 1.0F}));
    DK_REQUIRE_NEAR(dot(x, y), 0.0, 1.0e-6);
    DK_REQUIRE_NEAR(length(Vec3{3.0F, 4.0F, 12.0F}), 13.0, 1.0e-5);
    DK_REQUIRE_NEAR(distance({0.0F, 0.0F, 0.0F}, {0.0F, 3.0F, 4.0F}), 5.0, 1.0e-5);
    DK_REQUIRE_EQ(normalized(Vec3{}), (Vec3{}));
    DK_REQUIRE_EQ(component(x, 0), 1.0F);
    DK_REQUIRE_EQ(component({1.0F, 2.0F, 3.0F}, 1), 2.0F);
    DK_REQUIRE_EQ(component({1.0F, 2.0F, 3.0F}, 2), 3.0F);
    DK_REQUIRE_EQ(component({1.0F, 2.0F, 3.0F}, 9), 3.0F);
    DK_REQUIRE_EQ(min({1.0F, 5.0F, 3.0F}, {2.0F, 4.0F, 1.0F}), (Vec3{1.0F, 4.0F, 1.0F}));
    DK_REQUIRE_EQ(max({1.0F, 5.0F, 3.0F}, {2.0F, 4.0F, 1.0F}), (Vec3{2.0F, 5.0F, 3.0F}));
    Vec3 mutable_value{0.0F, 0.0F, 0.0F};
    mutable_value += x;
    DK_REQUIRE_EQ(mutable_value, x);
    mutable_value -= x;
    DK_REQUIRE_EQ(mutable_value, (Vec3{}));
    DK_REQUIRE_EQ(lerp(Vec3{0.0F, 0.0F, 0.0F}, Vec3{2.0F, 4.0F, 6.0F}, 0.5F), (Vec3{1.0F, 2.0F, 3.0F}));
}

DK_TEST_CASE(math_vec4) {
    const Vec4 a{1.0F, 2.0F, 3.0F, 4.0F};
    const Vec4 b{4.0F, 3.0F, 2.0F, 1.0F};
    DK_REQUIRE_EQ((a + b), (Vec4{5.0F, 5.0F, 5.0F, 5.0F}));
    DK_REQUIRE_EQ((a - b), (Vec4{-3.0F, -1.0F, 1.0F, 3.0F}));
    DK_REQUIRE_EQ((a * 2.0F), (Vec4{2.0F, 4.0F, 6.0F, 8.0F}));
    DK_REQUIRE_NEAR(dot(a, b), 20.0, 1.0e-5);
    DK_REQUIRE_EQ(a.xyz(), (Vec3{1.0F, 2.0F, 3.0F}));
    DK_REQUIRE_EQ(Vec4(Vec3{1.0F, 2.0F, 3.0F}, 1.0F).w, 1.0F);
}

DK_TEST_CASE(math_quat) {
    const Quat identity{};
    const Vec3 value{1.0F, 2.0F, 3.0F};
    DK_REQUIRE_EQ(rotate(identity, value), value);

    const Quat quarter_turn = from_axis_angle({0.0F, 1.0F, 0.0F}, kHalfPi);
    const Vec3 rotated = rotate(quarter_turn, {1.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(rotated.x, 0.0, 1.0e-5);
    DK_REQUIRE_NEAR(rotated.z, -1.0, 1.0e-5);

    const Quat product = quarter_turn * quarter_turn;
    const Vec3 doubled = rotate(product, {1.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(doubled.z, 0.0, 1.0e-5);
    DK_REQUIRE_NEAR(doubled.x, -1.0, 1.0e-5);

    DK_REQUIRE_NEAR(length(normalized(Quat{1.0F, 2.0F, 3.0F, 4.0F})), 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(length(normalized(Quat{0.0F, 0.0F, 0.0F, 0.0F})), 1.0, 1.0e-5);

    const Quat slerped = slerp(identity, quarter_turn, 0.5F);
    const Vec3 half_rotated = rotate(slerped, {1.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(half_rotated.x, std::cos(kPi / 4.0F), 1.0e-4);
    DK_REQUIRE_NEAR(slerp(identity, quarter_turn, 0.0F).w, 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(slerp(identity, quarter_turn, 1.0F).w, quarter_turn.w, 1.0e-5);

    const Quat opposite = slerp(identity, Quat{0.0F, 0.0F, 0.0F, -1.0F}, 0.5F);
    DK_REQUIRE_NEAR(length(opposite), 1.0, 1.0e-5);

    const Quat euler = from_euler(0.0F, kHalfPi, 0.0F);
    const Vec3 euler_rotated = rotate(euler, {1.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(euler_rotated.z, -1.0, 1.0e-5);
}

DK_TEST_CASE(math_matrix_basics) {
    const Mat4 identity = Mat4::identity();
    DK_REQUIRE_NEAR(identity.determinant(), 1.0, 1.0e-6);
    DK_REQUIRE_EQ(identity * identity, identity);

    const Mat4 translation = Mat4::translation({2.0F, 3.0F, 4.0F});
    const Vec3 point{1.0F, 1.0F, 1.0F};
    DK_REQUIRE_EQ(translation.transform_point(point), (Vec3{3.0F, 4.0F, 5.0F}));
    DK_REQUIRE_EQ(translation.transform_direction(point), point);

    const Mat4 scale = Mat4::scaling({2.0F, 3.0F, 4.0F});
    DK_REQUIRE_EQ(scale.transform_point(point), (Vec3{2.0F, 3.0F, 4.0F}));

    const Mat4 combined = translation * scale;
    DK_REQUIRE_EQ(combined.transform_point(point), (Vec3{4.0F, 6.0F, 8.0F}));

    const Mat4 transposed = combined.transposed();
    DK_REQUIRE_NEAR(transposed.at(3, 0), combined.at(0, 3), 1.0e-6);
    DK_REQUIRE_NEAR(transposed.at(0, 3), combined.at(3, 0), 1.0e-6);

    const Mat4 inverse = combined.inverse();
    const Mat4 product = combined * inverse;
    for (usize index = 0; index < 16; ++index) {
        DK_REQUIRE_NEAR(product.m[index], identity.m[index], 1.0e-5);
    }
    DK_REQUIRE_EQ(Mat4{}.inverse(), Mat4::identity());
    DK_REQUIRE(identity == Mat4::identity());
    DK_REQUIRE(!(identity == translation));
}

DK_TEST_CASE(math_matrix_transforms) {
    const Mat4 rotation = Mat4::rotation_y(kHalfPi);
    const Vec3 rotated = rotation.transform_point({1.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(rotated.x, 0.0, 1.0e-5);
    DK_REQUIRE_NEAR(rotated.z, -1.0, 1.0e-5);

    const Mat4 rotation_x = Mat4::rotation_x(kHalfPi);
    const Vec3 x_rotated = rotation_x.transform_point({0.0F, 1.0F, 0.0F});
    DK_REQUIRE_NEAR(x_rotated.y, 0.0, 1.0e-5);
    DK_REQUIRE_NEAR(x_rotated.z, 1.0, 1.0e-5);

    const Mat4 rotation_z = Mat4::rotation_z(kHalfPi);
    const Vec3 z_rotated = rotation_z.transform_point({1.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(z_rotated.x, 0.0, 1.0e-5);
    DK_REQUIRE_NEAR(z_rotated.y, 1.0, 1.0e-5);

    const Quat quat = from_axis_angle({0.0F, 1.0F, 0.0F}, kHalfPi);
    const Mat4 from_quat = Mat4::from_quat(quat);
    const Vec3 quat_rotated = from_quat.transform_point({1.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(quat_rotated.z, -1.0, 1.0e-5);
}

DK_TEST_CASE(math_camera_matrices) {
    const Mat4 view = Mat4::look_at({0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    const Vec3 origin_in_view = view.transform_point({0.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(origin_in_view.z, -5.0, 1.0e-5);

    const Vec3 forward = view.transform_direction({0.0F, 0.0F, -1.0F});
    DK_REQUIRE_NEAR(forward.z, -1.0, 1.0e-5);

    const Mat4 degenerate = Mat4::look_at({1.0F, 1.0F, 1.0F}, {1.0F, 1.0F, 1.0F}, {0.0F, 1.0F, 0.0F});
    const Mat4 parallel_up = Mat4::look_at({0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F});
    DK_REQUIRE_NEAR(degenerate.determinant(), 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(parallel_up.determinant(), 1.0, 1.0e-5);

    const Mat4 projection = Mat4::perspective(kHalfPi * 0.5F, 1.5F, 0.5F, 50.0F);
    const Vec4 near_point = projection * Vec4{0.0F, 0.0F, -0.5F, 1.0F};
    const Vec4 far_point = projection * Vec4{0.0F, 0.0F, -50.0F, 1.0F};
    DK_REQUIRE_NEAR(near_point.z / near_point.w, 0.0, 1.0e-5);
    DK_REQUIRE_NEAR(far_point.z / far_point.w, 1.0, 1.0e-5);
    DK_REQUIRE(near_point.w > 0.0F);
    DK_REQUIRE(far_point.w > 0.0F);

    const Vec4 top_point = projection * Vec4{0.0F, 1.0F, -1.0F, 1.0F};
    DK_REQUIRE(top_point.y < 0.0F);

    const Mat4 ortho = Mat4::orthographic(-10.0F, 10.0F, -5.0F, 5.0F, 0.1F, 100.0F);
    const Vec4 center = ortho * Vec4{0.0F, 0.0F, -0.1F, 1.0F};
    DK_REQUIRE_NEAR(center.z, 0.0, 1.0e-5);
}

DK_TEST_CASE(math_transform) {
    Transform transform{};
    transform.position = {1.0F, 2.0F, 3.0F};
    transform.rotation = from_axis_angle({0.0F, 1.0F, 0.0F}, kHalfPi);
    transform.scale = {2.0F, 2.0F, 2.0F};
    const Vec3 transformed = transform.matrix().transform_point({1.0F, 0.0F, 0.0F});
    DK_REQUIRE_NEAR(transformed.x, 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(transformed.y, 2.0, 1.0e-5);
    DK_REQUIRE_NEAR(transformed.z, 1.0, 1.0e-5);

    const Transform moved = Transform::from_position({4.0F, 5.0F, 6.0F});
    DK_REQUIRE_EQ(moved.position, (Vec3{4.0F, 5.0F, 6.0F}));
}

DK_TEST_CASE(math_scalar_helpers) {
    DK_REQUIRE_NEAR(radians(180.0F), kPi, 1.0e-5);
    DK_REQUIRE_NEAR(degrees(kPi), 180.0, 1.0e-5);
    DK_REQUIRE_EQ(clamp(5.0F, 0.0F, 1.0F), 1.0F);
    DK_REQUIRE_EQ(clamp(-5.0F, 0.0F, 1.0F), 0.0F);
    DK_REQUIRE_EQ(clamp(5U, 0U, 3U), 3U);
    DK_REQUIRE_EQ(saturate(-1.0F), 0.0F);
    DK_REQUIRE_EQ(saturate(2.0F), 1.0F);
    DK_REQUIRE_EQ(lerp(0.0F, 10.0F, 0.25F), 2.5F);
    DK_REQUIRE_EQ(smoothstep(0.0F, 1.0F, 0.0F), 0.0F);
    DK_REQUIRE_EQ(smoothstep(0.0F, 1.0F, 1.0F), 1.0F);
    DK_REQUIRE(approx_equal(1.0F, 1.000001F, 1.0e-4F));
    DK_REQUIRE(!approx_equal(1.0F, 1.1F, 1.0e-4F));
    DK_REQUIRE_EQ(sign_of(-3.0F), -1.0F);
    DK_REQUIRE_EQ(sign_of(3.0F), 1.0F);
}
