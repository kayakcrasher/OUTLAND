#include "outland/world/assets/VerdanArchitecture.hpp"
#include "outland/world/assets/VerdaGeometry.hpp"
#include <rlgl.h>
#include <algorithm>
#include <tuple>
#include <utility>

namespace outland::world::assets {

void VerdanArchitecture::draw_window(
    const Vector3 position,
    const float width,
    const float height,
    const HouseStyle& style
) {
    // Dark recess behind glass.
    DrawCube(
        position,
        width + 0.18F,
        height + 0.18F,
        0.12F,
        style.trim
    );

    DrawCube(
        {
            position.x,
            position.y,
            position.z - 0.07F
        },
        width,
        height,
        0.06F,
        style.glass
    );

    // Window divider.
    DrawCube(
        {
            position.x,
            position.y,
            position.z - 0.11F
        },
        0.07F,
        height,
        0.04F,
        style.trim
    );
}

void VerdanArchitecture::draw_door(
    const Vector3 position,
    const HouseStyle& style,
    const float open
) {
    // Hinged on the left jamb, swinging in (toward +Z, the inside) as it opens.
    rlPushMatrix();
    rlTranslatef(position.x - 0.675F, position.y, position.z);
    rlRotatef(-100.0F * std::clamp(open, 0.0F, 1.0F), 0.0F, 1.0F, 0.0F);
    DrawCube({0.675F, 0.0F, 0.0F}, 1.35F, 2.35F, 0.15F, style.trim);
    DrawCube({0.675F, 0.0F, -0.09F}, 1.12F, 2.12F, 0.08F, Color{82, 65, 48, 255});
    // Handles, both sides.
    DrawSphereEx({1.055F, 0.0F, -0.17F}, 0.07F, 4, 6, Color{170, 150, 95, 255});
    DrawSphereEx({1.055F, 0.0F, 0.11F}, 0.06F, 4, 6, Color{170, 150, 95, 255});
    rlPopMatrix();
}

void VerdanArchitecture::draw_front_door(const Vector3 ground_position, const Vector3 size, const HouseStyle& style, const float open) {
    draw_door({ground_position.x, ground_position.y + 1.60F, ground_position.z - size.z * 0.5F - 0.06F}, style, open);
}

void VerdanArchitecture::draw_balcony(
    const Vector3 position,
    const float width
) {
    // Balcony slab.
    DrawCube(
        position,
        width,
        0.18F,
        1.35F,
        Color{
            115,
            112,
            100,
            255
        }
    );

    const float front_z =
        position.z - 0.67F;

    // Rail.
    DrawCube(
        {
            position.x,
            position.y + 0.75F,
            front_z
        },
        width,
        0.08F,
        0.08F,
        DARKGRAY
    );

    // Vertical railing.
    for (
        float x = -width * 0.45F;
        x <= width * 0.45F;
        x += 0.65F
    ) {
        DrawCube(
            {
                position.x + x,
                position.y + 0.38F,
                front_z
            },
            0.06F,
            0.75F,
            0.06F,
            DARKGRAY
        );
    }
}

void VerdanArchitecture::draw_roof(
    const Vector3 position,
    const Vector3 building_size,
    const HouseStyle& style
) {
    const auto vertices = roof_vertices(position, building_size);
    for (std::size_t face = 0; face < roof_faces.size(); ++face) {
        const auto indices = roof_faces[face];
        const Color color = face < 2 ? style.plaster : style.roof;
        DrawTriangle3D(vertices[indices[0]], vertices[indices[1]], vertices[indices[2]], color);
    }
    // Fascia on both eaves; no wireframe edges in the finished silhouette.
    for (float side : {-1.0F, 1.0F}) {
        DrawCube({position.x + side * (building_size.x * 0.5F + 0.35F),
                  position.y + building_size.y, position.z},
                 0.12F, 0.18F, building_size.z + 0.7F, style.trim);
    }
}

void VerdanArchitecture::draw_house(
    const Vector3 ground_position,
    const Vector3 size,
    const HouseStyle& style,
    const bool detailed,
    const float door
) {
    // Foundation.
    DrawCube(
        {
            ground_position.x,
            ground_position.y + 0.22F,
            ground_position.z
        },
        size.x + 0.25F,
        0.44F,
        size.z + 0.25F,
        style.foundation
    );

    // --------------------------------------------------------
    // PLAYABLE HOUSE SHELL
    // --------------------------------------------------------
    //
    // OUTLAND buildings are gameplay spaces, not solid props.
    // Build the exterior from individual wall sections so the
    // front entrance is a real opening into the structure.

    constexpr float wall_thickness = 0.24F;
    constexpr float doorway_width = 1.45F;
    constexpr float doorway_height = 2.35F;

    const float wall_center_y =
        ground_position.y +
        size.y * 0.5F +
        0.44F;

    const float front_z =
        ground_position.z -
        size.z * 0.5F;

    const float back_z =
        ground_position.z +
        size.z * 0.5F;

    // Back wall.
    DrawCube(
        {
            ground_position.x,
            wall_center_y,
            back_z
        },
        size.x,
        size.y,
        wall_thickness,
        style.plaster
    );

    // Left wall.
    DrawCube(
        {
            ground_position.x - size.x * 0.5F,
            wall_center_y,
            ground_position.z
        },
        wall_thickness,
        size.y,
        size.z,
        style.plaster
    );

    // Right wall.
    DrawCube(
        {
            ground_position.x + size.x * 0.5F,
            wall_center_y,
            ground_position.z
        },
        wall_thickness,
        size.y,
        size.z,
        style.plaster
    );

    // --------------------------------------------------------
    // FRONT WALL WITH REAL OPENINGS
    // --------------------------------------------------------
    // Layout:
    //
    //   [ WINDOW ]   [ DOOR ]   [ WINDOW ]
    //
    // These are actual holes in the wall geometry.

    constexpr float window_width = 1.25F;
    constexpr float window_height = 1.35F;

    // Front-wall pieces are measured upward from the top of
    // the 0.44 m foundation. The visible window center is
    // 1.75 m above ground, so convert it into wall-local Y.
    constexpr float foundation_height = 0.44F;
    constexpr float window_world_center_y = 1.75F;
    constexpr float window_center_y =
        window_world_center_y - foundation_height;

    const float window_bottom =
        window_center_y - window_height * 0.5F;

    const float window_top =
        window_center_y + window_height * 0.5F;

    const float window_x =
        size.x * 0.29F;

    const float left_window_left =
        -window_x - window_width * 0.5F;

    const float left_window_right =
        -window_x + window_width * 0.5F;

    const float right_window_left =
        window_x - window_width * 0.5F;

    const float right_window_right =
        window_x + window_width * 0.5F;

    auto draw_front_piece =
        [&](float x_min,
            float x_max,
            float y_min,
            float y_max) {

            if (x_max <= x_min || y_max <= y_min) {
                return;
            }

            DrawCube(
                {
                    ground_position.x +
                        (x_min + x_max) * 0.5F,
                    ground_position.y +
                        0.44F +
                        (y_min + y_max) * 0.5F,
                    front_z
                },
                x_max - x_min,
                y_max - y_min,
                wall_thickness,
                style.plaster
            );
        };

    const float left_edge = -size.x * 0.5F;
    const float right_edge = size.x * 0.5F;

    // Solid vertical wall sections between openings.
    draw_front_piece(
        left_edge,
        left_window_left,
        0.0F,
        size.y
    );

    draw_front_piece(
        left_window_right,
        -doorway_width * 0.5F,
        0.0F,
        size.y
    );

    draw_front_piece(
        doorway_width * 0.5F,
        right_window_left,
        0.0F,
        size.y
    );

    draw_front_piece(
        right_window_right,
        right_edge,
        0.0F,
        size.y
    );

    // Wall below each window.
    draw_front_piece(
        left_window_left,
        left_window_right,
        0.0F,
        window_bottom
    );

    draw_front_piece(
        right_window_left,
        right_window_right,
        0.0F,
        window_bottom
    );

    // Wall above each window.
    draw_front_piece(
        left_window_left,
        left_window_right,
        window_top,
        size.y
    );

    draw_front_piece(
        right_window_left,
        right_window_right,
        window_top,
        size.y
    );

    // Header above the doorway.
    draw_front_piece(
        -doorway_width * 0.5F,
        doorway_width * 0.5F,
        doorway_height,
        size.y
    );

    const float front =
        front_z - 0.06F;

    // The front door is drawn live on its own when the shell is recorded (door < 0 leaves it out).
    if (detailed && door >= 0) {
        draw_door(
            {
                ground_position.x,
                ground_position.y + 1.60F,
                front
            },
            style,
            door
        );
    }

    // The house's dressing. (It used to sit inside the door's test above, so the recorded shell -
    // drawn without its door - lost all of it: no upstairs windows, sills, trim or chimney, a box.)
    // Everything here lies on or outside the walls and keeps clear of the doorway and the ground-floor
    // window openings, which stay real gameplay openings (collision is unchanged).
    if (detailed) {
        const float gx = ground_position.x, gy = ground_position.y, gz = ground_position.z;
        const float face = wall_thickness * 0.5F;
        const Color brick{142, 70, 54, 255};
        const Color shutter{static_cast<unsigned char>(style.trim.r * 0.7F + 30), static_cast<unsigned char>(style.trim.g * 0.7F + 50),
                            static_cast<unsigned char>(style.trim.b * 0.7F + 40), 255};

        // A glazed window on a wall's outer face: `yaw` turns the window's outward (-Z) side to face out.
        const auto window_on = [&](Vector3 at, float yaw, float w, float h) {
            rlPushMatrix();
            rlTranslatef(at.x, at.y, at.z);
            rlRotatef(yaw, 0.0F, 1.0F, 0.0F);
            draw_window({0.0F, 0.0F, 0.0F}, w, h, style);
            // Its sill.
            DrawCube({0.0F, -h * 0.5F - 0.12F, -0.12F}, w + 0.3F, 0.08F, 0.2F, style.foundation);
            // And a shutter each side.
            for (const float side : {-1.0F, 1.0F})
                DrawCube({side * (w * 0.5F + 0.42F), 0.0F, -0.06F}, 0.48F, h + 0.1F, 0.06F, shutter);
            rlPopMatrix();
        };
        const float ground_row = gy + 1.75F;                   // the ground floor's windows (as the front's openings)
        const float upper_row = gy + size.y * 0.70F;           // the upper floor's

        // The ground-floor openings in front: framed round and shuttered, the opening left clear.
        for (const float side : {-1.0F, 1.0F}) {
            const float cx = gx + side * size.x * 0.29F;
            const float z = front_z - face - 0.03F;
            const float w = window_width, h = window_height;
            DrawCube({cx, ground_row + h * 0.5F + 0.07F, z}, w + 0.28F, 0.14F, 0.07F, style.trim);   // head
            for (const float edge : {-1.0F, 1.0F}) {
                DrawCube({cx + edge * (w * 0.5F + 0.07F), ground_row, z}, 0.14F, h, 0.07F, style.trim);   // jambs
                DrawCube({cx + edge * (w * 0.5F + 0.42F), ground_row, z - 0.02F}, 0.48F, h + 0.1F, 0.06F, shutter);
            }
        }

        // Windows round the sides and the back (the walls there have no openings: glazing on the face).
        for (const float side : {-1.0F, 1.0F}) {
            for (const float along : {-0.22F, 0.22F}) {
                const Vector3 at{gx + side * (size.x * 0.5F + face), ground_row, gz + along * size.z};
                window_on(at, side < 0 ? 90.0F : -90.0F, 1.1F, 1.25F);
                if (style.upper_floor) window_on({at.x, upper_row, at.z}, side < 0 ? 90.0F : -90.0F, 1.1F, 1.25F);
            }
            const Vector3 back{gx + side * size.x * 0.27F, ground_row, back_z + face};
            window_on(back, 180.0F, 1.2F, 1.3F);
            if (style.upper_floor) window_on({back.x, upper_row, back.z}, 180.0F, 1.2F, 1.3F);
        }

        if (style.upper_floor) {
            // The upstairs windows in front, and a band round the house between the floors.
            for (const float side : {-1.0F, 1.0F})
                window_on({gx + side * size.x * 0.27F, upper_row, front - 0.0F}, 0.0F, 1.30F, 1.40F);
            DrawCube({gx, gy + size.y * 0.5F + 0.44F, gz}, size.x + 0.3F, 0.16F, size.z + 0.3F, style.trim);
        }

        if (style.balcony) {
            draw_balcony(
                {
                    gx,
                    gy + size.y * 0.57F,
                    front - 0.55F
                },
                size.x * 0.72F
            );
        } else {
            // A hood over the front door on two brackets.
            const float y = gy + 0.44F + doorway_height + 0.35F;
            DrawCube({gx, y, front - 0.5F}, doorway_width + 0.9F, 0.12F, 1.0F, style.roof);
            for (const float side : {-1.0F, 1.0F})
                DrawCube({gx + side * (doorway_width * 0.5F + 0.3F), y - 0.3F, front - 0.25F}, 0.1F, 0.5F, 0.5F, style.trim);
        }

        // Entry steps, the corner boards.
        DrawCube({gx, gy + 0.11F, front - 0.55F}, 1.8F, 0.22F, 1.1F, style.foundation);
        DrawCube({gx, gy + 0.33F, front - 0.25F}, 1.5F, 0.22F, 0.5F, style.foundation);
        for (const float side : {-1.0F, 1.0F}) {
            DrawCube({gx + side * size.x * 0.29F, gy + 1.04F, front - 0.13F}, 1.55F, 0.12F, 0.32F, style.foundation);   // front sills
            for (const float end : {-1.0F, 1.0F})
                DrawCube({gx + side * (size.x * 0.5F - 0.08F), gy + size.y * 0.5F + 0.44F, gz + end * (size.z * 0.5F - 0.08F)},
                         0.2F, size.y, 0.2F, style.trim);
        }

        // The roof's dressing: trim down both gables' edges, a small window in each gable, a brick
        // chimney with its cap.
        const auto roof = roof_vertices({gx, gy + 0.44F, gz}, size);
        for (const auto& [a, apex, b, out] : {std::tuple{0, 4, 1, -0.03F}, std::tuple{3, 5, 2, 0.03F}}) {
            for (const auto& [p, q] : {std::pair{a, apex}, std::pair{apex, b}}) {
                Vector3 top0 = roof[static_cast<std::size_t>(p)], top1 = roof[static_cast<std::size_t>(q)];
                top0.z += out;top1.z += out;
                draw_quad(top0, top1, {top1.x, top1.y - 0.22F, top1.z}, {top0.x, top0.y - 0.22F, top0.z}, style.trim);
                draw_quad({top0.x, top0.y - 0.22F, top0.z}, {top1.x, top1.y - 0.22F, top1.z}, top1, top0, style.trim);
            }
            const Vector3 gable{gx, gy + 0.44F + size.y + size.x * 0.22F * 0.35F, roof[static_cast<std::size_t>(a)].z + out * 2};
            window_on(gable, out < 0 ? 0.0F : 180.0F, 0.8F, 0.6F);
        }
        const Vector3 chimney{gx + size.x * 0.24F, gy + size.y + 0.44F + size.x * 0.18F, gz + size.z * 0.2F};
        DrawCube(chimney, 0.65F, size.x * 0.24F, 0.65F, brick);
        DrawCube({chimney.x, chimney.y + size.x * 0.12F + 0.06F, chimney.z}, 0.8F, 0.12F, 0.8F, style.foundation);
    }

    draw_roof(
        {
            ground_position.x,
            ground_position.y + 0.44F,
            ground_position.z
        },
        size,
        style
    );
}

} // namespace outland::world::assets
