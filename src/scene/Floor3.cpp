#include "scene/Floor3.h"

#include <algorithm>

namespace {

// Everything below is in pixels of the plan photo DSCF3043 (cropped and resized to 2400 wide),
// squared by hand: the corridor from x = 125 to the east door at x = 1897 is taken as 89 m.
constexpr float kPixelsPerMetre = (1897.0f - 125.0f) / 89.0f;
constexpr float kHeight = 3.2f;
constexpr float kParapet = 1.1f;
constexpr float kRise = kHeight / 20;  // two flights of 10 steps per storey
constexpr float kMid = 348.0f;         // middle of the corridor

const glm::vec3 kWhite{1.0f};  // textured surfaces keep the colours of the picture
const glm::vec3 kWarm{1.15f, 1.12f, 1.05f};  // the cream crop was taken under an overcast sky
const glm::vec3 kWood{0.30f, 0.12f, 0.09f};

float mx(float px) { return (px - 125.0f) / kPixelsPerMetre; }
float mz(float py) { return (py - 95.0f) / kPixelsPerMetre; }

class Builder {
public:
    Floor3 floor;
    SceneNode* current = nullptr;  // where new boxes go

    // A box given by its rectangle on the plan and its bottom and top in metres.
    void box(const char* name, float x1, float y1, float x2, float y2, float bottom, float top,
             const glm::vec3& color, float specular = 0.1f, Material material = Material::Plain) {
        current->boxes.push_back(makeBox(name, {(mx(x1) + mx(x2)) / 2, (bottom + top) / 2, (mz(y1) + mz(y2)) / 2},
                                         {mx(x2) - mx(x1), top - bottom, mz(y2) - mz(y1)}, color, specular, material));
    }

    // Boxes from here on belong to this child of the root, created the first time it is named.
    void group(const char* name) {
        for (auto& child : floor.root.children)
            if (child.name == name) {
                current = &child;
                return;
            }
        floor.root.children.push_back({name});
        current = &floor.root.children.back();
    }

    // Lintel and two leaves for the opening at x in a wall along X; `out` is the corridor side.
    void doorway(const char* name, float x, float wallY, float out) {
        Door door;
        door.node.name = name;
        SceneNode* parent = current;
        current = &door.node;
        box("dintel", x - 18, wallY - 1.5f, x + 18, wallY + 1.5f, 2.4f, kHeight, kWarm, 0.1f, Material::Cream);
        const float width = 18.0f / kPixelsPerMetre;
        for (float side : {-1.0f, 1.0f}) {
            SceneNode hinge;
            hinge.name = side < 0 ? "bisagra izquierda" : "bisagra derecha";
            hinge.position = {mx(x + side * 18), 0.0f, mz(wallY + out * 2.0f)};
            hinge.rotation = glm::angleAxis(glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));  // open
            hinge.boxes = {makeBox("hoja", {-side * width / 2, 1.2f, 0.0f}, {width, 2.4f, 0.08f}, kWhite, 0.3f,
                                   Material::Door)};
            door.node.children.push_back(hinge);
        }
        parent->children.push_back(door.node);
        floor.doors.push_back(door);
        current = parent;
    }
    void slab(float x1, float y1, float x2, float y2) {
        box("piso", x1, y1, x2, y2, -0.2f, 0.0f, kWhite, 0.4f, Material::Floor);  // wet tiles shine
    }
    // "pared" is what agents collide with.
    void building(float x1, float y1, float x2, float y2) {
        box("pared", x1, y1, x2, y2, 0.0f, kHeight, kWhite, 0.05f, Material::Brick);
    }
    void parapet(float x1, float y1, float x2, float y2) {
        box("pared", x1, y1, x2, y2, 0.0f, kParapet, kWarm, 0.1f, Material::Cream);
    }
    // A classroom wall along X with a high window: sill, glass pane and lintel instead of one box.
    void glazed(float y, float x1, float x2, float from, float to) {
        wallH(y, x1, from);
        box("pared", from, y - 1.5f, to, y + 1.5f, 0.0f, 2.35f, kWhite, 0.05f, Material::Brick);
        box("vidrio", from, y - 0.4f, to, y + 0.4f, 2.35f, 3.0f, kWhite, 0.9f, Material::Glass);
        box("dintel", from, y - 1.5f, to, y + 1.5f, 3.0f, kHeight, kWhite, 0.05f, Material::Brick);
        wallH(y, to, x2);
    }
    // Ceiling of an open classroom; the application hides it when the camera looks from above.
    void roof(float x1, float y1, float x2, float y2) {
        box("techo", x1, y1, x2, y2, kHeight, kHeight + 0.15f, kWarm, 0.05f, Material::Cream);
    }
    // Walls along X (at plan row y) or along Z (at plan column x).
    void wallH(float y, float x1, float x2) { building(x1, y - 1.5f, x2, y + 1.5f); }
    void wallV(float x, float y1, float y2) { building(x - 1.5f, y1, x + 1.5f, y2); }
    // A bench, long along X: the plan draws eight rows per classroom.
    void desks(float x1, float x2, float firstRow) {
        for (int row = 0; row < 8; ++row) {
            const float y = firstRow + 24.0f * row;
            box("mesa", x1, y, x2, y + 10, 0.0f, 0.75f, {0.55f, 0.35f, 0.20f});
        }
    }
    void column(float x, float y) {
        box("columna", x - 5, y - 4, x + 5, y + 4, 0.0f, kHeight + 0.1f, kWarm, 0.1f, Material::Cream);
    }
    // Closed double door on a wall that runs along X.
    void door(float x, float wallY) {
        box("puerta", x - 18, wallY - 2, x + 18, wallY + 2, 0.0f, 2.4f, kWhite, 0.3f, Material::Door);
    }
    // Pictures and fittings on a wall that runs along X: drawn only, nobody collides with them.
    // `out` is +1 when the face looks towards +Z (south), -1 towards -Z.
    void hung(float x, float wallY, float out, float width, float bottom, float top, Material material) {
        box("decor", x - width / 2, wallY + out * 1.5f - 1.0f, x + width / 2, wallY + out * 1.5f + 1.0f, bottom, top,
            kWhite, 0.2f, material);
    }
    // High barred windows of a classroom wall, between two columns.
    void windows(float x1, float x2, float wallY, float out) {
        box("ventana", x1, wallY + out * 1.0f - 1.0f, x2, wallY + out * 1.0f + 1.0f, 2.35f, 3.0f, kWhite, 0.5f,
            Material::Window);
    }

    // Stairs going down from the edge (x, y) of a well, `along` the descent and `across` it (plan
    // units, one of x/y zero in each): a flight, a landing and the flight back. Only drawn: agents
    // leave the simulation at the top.
    void stairs(const glm::vec2& top, const glm::vec2& along, const glm::vec2& across) {
        const float width = glm::length(across), run = 0.3f * kPixelsPerMetre;
        const glm::vec2 a = glm::normalize(along), c = glm::normalize(across);
        const auto piece = [&](float from, float to, float side1, float side2, float height) {
            const glm::vec2 p = top + a * from + c * side1, q = top + a * to + c * side2;
            const float x1 = std::min(p.x, q.x), y1 = std::min(p.y, q.y), x2 = std::max(p.x, q.x), y2 = std::max(p.y, q.y);
            box("escalon", x1, y1, x2, y2, height - kRise, height - 0.02f, kWhite, 0.2f, Material::Riser);
            box("escalon", x1, y1, x2, y2, height - 0.02f, height, kWhite, 0.2f, Material::Step);
        };
        for (int i = 0; i < 10; ++i) {
            piece(i * run, (i + 1) * run, 0.0f, width / 2, -(i + 1) * kRise);
            piece((9 - i) * run, (10 - i) * run, width / 2, width, -(11 + i) * kRise);
        }
        piece(10 * run, glm::length(along), 0.0f, width, -10 * kRise);
    }

    int node(float px, float py) {
        floor.graph.nodes.push_back({mx(px), 0.0f, mz(py)});
        return static_cast<int>(floor.graph.nodes.size()) - 1;
    }
    void link(int a, int b) { floor.graph.edges.push_back({a, b}); }
};

}  // namespace

std::vector<SceneObject> doorLeaves(const Door& door, bool closed) {
    SceneNode node = door.node;
    if (closed)
        for (SceneNode& hinge : node.children) hinge.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    std::vector<SceneObject> boxes, leaves;
    flatten(node, boxes);
    for (const auto& box : boxes)
        if (box.name == "hoja") leaves.push_back(box);
    return leaves;
}

Floor3 makeFloor3() {
    Builder b;
    Floor3& f = b.floor;

    f.root.name = "pool_floor3";
    b.group("circulacion");
    // Floor, leaving the three stair wells open. The first slab is the corridor.
    b.slab(125, 298, 1897, 405);
    b.slab(808, 405, 908, 525);    // landing of the central stairs
    b.slab(1110, 283, 1897, 298);  // north edge of the open part

    b.group("aulas norte");
    // North block, open: aulas 306, 305 and 304, door on the corridor side.
    b.slab(228, 95, 1110, 298);
    b.wallH(95, 228, 1110);
    for (float x : {228.0f, 522.0f, 815.0f, 1110.0f}) b.wallV(x, 95, 298);
    b.wallH(298, 228, 284);
    b.glazed(298, 320, 578, 336, 498);
    b.glazed(298, 614, 872, 630, 792);
    b.glazed(298, 908, 1110, 923, 1085);
    for (float x : {228.0f, 522.0f, 815.0f}) b.roof(x, 95, x + 294, 298);
    b.group("aulas sur");
    // South block: offices closed, aulas 302 and 301 open.
    b.building(908, 405, 1210, 635);
    b.slab(1210, 405, 1800, 635);
    b.wallH(635, 1210, 1800);
    for (float x : {1510.0f, 1800.0f}) b.wallV(x, 405, 635);
    b.glazed(405, 1210, 1417, 1240, 1390);
    b.glazed(405, 1453, 1704, 1540, 1690);
    for (float x : {1210.0f, 1510.0f}) b.roof(x, 405, x + 295, 635);
    b.wallH(405, 1740, 1800);
    b.group("aulas norte");
    b.desks(340, 500, 105);
    b.desks(634, 794, 105);
    b.desks(928, 1088, 105);
    for (float x : {250.0f, 544.0f, 837.0f}) b.box("mesa", x, 115, x + 28, 135, 0.0f, 0.75f, kWood);
    b.group("aulas sur");
    // Benches and teachers' desks, leaving the door side free.
    for (float x : {1222.0f, 1522.0f}) b.desks(x, x + 160, 432);
    for (float x : {1462.0f, 1750.0f}) b.box("mesa", x, 590, x + 28, 610, 0.0f, 0.75f, kWood);
    b.group("oficinas");
    b.building(1632, 110, 1818, 280);   // infrastructure offices, base of the north wing
    b.building(1897, 280, 2210, 550);   // inspection committee

    b.group("circulacion");
    for (float x : {228.0f, 375.0f, 522.0f, 668.0f, 815.0f, 962.0f, 1105.0f}) b.column(x, 298);
    for (float x : {913.0f, 1008.0f, 1112.0f, 1210.0f, 1360.0f, 1510.0f, 1655.0f, 1795.0f}) b.column(x, 405);
    for (float x : {933.0f, 1090.0f, 1184.0f}) b.door(x, 405);
    b.door(1725, 280);
    b.box("puerta", 1895, 337, 1899, 373, 0.0f, 2.4f, kWhite, 0.4f, Material::Gate);  // committee, barred

    // Windows, doors and whiteboards of the classrooms. Positions estimated from the photos.
    b.group("aulas norte");
    for (float x : {231.0f, 525.0f, 818.0f})
        b.box("decor", x, 165, x + 1.5f, 235, 0.9f, 2.2f, kWhite, 0.4f, Material::Board);
    b.doorway("puerta aula 306", 302, 298, 1);
    b.doorway("puerta aula 305", 596, 298, 1);
    b.doorway("puerta aula 304", 890, 298, 1);
    b.group("aulas sur");
    for (float x : {933.0f, 1090.0f, 1184.0f}) b.windows(x - 45, x + 45, 405, -1);
    for (float x : {1796.0f, 1506.0f})
        b.box("decor", x, 485, x + 1.5f, 555, 0.9f, 2.2f, kWhite, 0.4f, Material::Board);
    b.doorway("puerta aula 302", 1435, 405, -1);
    b.doorway("puerta aula 301", 1722, 405, -1);

    b.group("equipamiento");
    // Signs, extinguishers, bins and floodlights seen in the photos.
    b.hung(228, 302.5f, 1, 7, 1.6f, 2.5f, Material::SignFloor);
    b.hung(251, 298, 1, 12, 1.75f, 2.15f, Material::SignPool);
    b.hung(962, 302.5f, 1, 6, 1.7f, 2.2f, Material::SignSafe);
    b.hung(1008, 400.0f, -1, 6, 1.7f, 2.15f, Material::SignExit);
    b.hung(1795, 400.0f, -1, 6, 1.7f, 2.15f, Material::SignExit);
    for (float x : {350.0f, 960.0f}) {
        b.hung(x, 298, 1, 7, 1.55f, 2.0f, Material::SignExtinguisher);
        b.box("decor", x - 3, 300, x + 3, 306, 0.9f, 1.45f, {0.75f, 0.08f, 0.06f}, 0.6f);
    }
    b.box("decor", 520, 301, 531, 311, 0.0f, 0.9f, {0.25f, 0.65f, 0.25f}, 0.3f);
    b.box("decor", 1865, 283, 1877, 295, 0.0f, 0.9f, {0.55f, 0.56f, 0.58f}, 0.3f);
    for (float x : {450.0f, 750.0f, 1050.0f})
        b.box("decor", x - 6, 299, x + 6, 305, 2.95f, 3.15f, {0.15f, 0.16f, 0.18f}, 0.8f);
    // Red band along the corridor floor and rough reddish panels on the long parapet.
    b.box("decor", 125, 385, 808, 390, 0.001f, 0.004f, {0.55f, 0.22f, 0.18f}, 0.4f);
    for (float x : {160.0f, 330.0f, 500.0f})
        b.box("decor", x, 404.0f, x + 130, 405.0f, 0.15f, 0.9f, kWhite, 0.05f, Material::Rough);

    b.group("circulacion");
    // Parapets: the open sides of the corridor and the three stair wells.
    b.parapet(121, 165, 125, 405);    // west end
    b.parapet(125, 405, 808, 409);    // south, west half
    b.parapet(1110, 279, 1632, 283);  // north, open part
    b.parapet(1818, 276, 1897, 280);
    b.parapet(125, 161, 228, 165);    // west well
    b.parapet(125, 298, 130, 302);
    b.parapet(630, 405, 634, 525);    // central well
    b.parapet(630, 525, 908, 529);
    b.parapet(1800, 500, 1897, 504);  // east well

    b.group("escaleras");
    b.stairs({125, 298}, {0, -133}, {103, 0});
    b.stairs({808, 409}, {-174, 0}, {0, 116});
    b.stairs({1800, 405}, {0, 95}, {97, 0});

    // Corridor waypoints, west to east, along its middle.
    const std::vector<float> columns = {176, 302, 596, 858, 890, 933, 1090, 1184, 1435, 1722, 1725, 1853, 1872};
    std::vector<int> spine;
    for (float x : columns) {
        spine.push_back(b.node(x, kMid));
        if (spine.size() > 1) b.link(spine[spine.size() - 2], spine.back());
    }
    const auto at = [&](float x) {
        const auto it = std::find(columns.begin(), columns.end(), x);
        return spine.at(static_cast<size_t>(it - columns.begin()));
    };
    // A named spot reached from the corridor: one edge, so blocking it closes that place.
    const auto spot = [&](std::vector<Room>& list, const char* name, int from, float x, float y) {
        const int node = b.node(x, y);
        b.link(from, node);
        list.push_back({name, node});
    };

    // Open classrooms: through the door to a waypoint inside.
    size_t doorIndex = 0;  // rooms are listed in the order their doorways were built
    const auto room = [&](const char* name, float x, float wallY, float insideY) {
        const int door = b.node(x, wallY);
        f.doors.at(doorIndex++).edge = static_cast<int>(f.graph.edges.size());
        b.link(at(x), door);
        spot(f.rooms, name, door, x, insideY);
    };
    room("Aula 306", 302, 298, 220);
    room("Aula 305", 596, 298, 220);
    room("Aula 304", 890, 298, 220);
    spot(f.rooms, "Of. de Economia", at(933), 933, 385);
    spot(f.rooms, "Of. de Contabilidad", at(1090), 1090, 385);
    spot(f.rooms, "Of. de Administracion", at(1184), 1184, 385);
    room("Aula 302", 1435, 405, 490);
    room("Aula 301", 1722, 405, 490);
    spot(f.rooms, "Of. de Infraestructura", at(1725), 1725, 302);
    spot(f.rooms, "Comision de Fiscalizacion", at(1872), 1872, 318);

    spot(f.exits, "la escalera oeste", at(176), 176, 303);
    const int turn = b.node(858, 467);
    b.link(at(858), turn);
    spot(f.exits, "la escalera central", turn, 820, 467);
    spot(f.exits, "la escalera este", at(1853), 1848, 398);

    // Lights: sun, wall floodlights, emergency along the corridor.
    Light sun;
    sun.type = Light::Type::Directional;
    sun.group = Light::Group::Sun;
    sun.direction = glm::normalize(glm::vec3(-0.4f, -1.0f, -0.6f));
    sun.color = glm::vec3(0.55f, 0.55f, 0.55f);  // open-air corridor, overcast sky
    f.lights.push_back(sun);
    for (float x : {176.0f, 400.0f, 620.0f, 858.0f, 1090.0f, 1320.0f, 1550.0f, 1853.0f}) {
        Light lamp;
        lamp.position = {mx(x), kHeight - 0.2f, mz(kMid)};
        lamp.color = glm::vec3(0.35f);
        f.lights.push_back(lamp);
    }
    // One light inside each classroom, now that they have a ceiling.
    for (const glm::vec2 at : {glm::vec2(375, 196), glm::vec2(669, 196), glm::vec2(962, 196), glm::vec2(1360, 520), glm::vec2(1655, 520)}) {
        Light lamp;
        lamp.position = {mx(at.x), kHeight - 0.2f, mz(at.y)};
        lamp.color = glm::vec3(0.55f);
        f.lights.push_back(lamp);
    }
    for (float x : {350.0f, 858.0f, 1350.0f, 1800.0f}) {
        Light lamp;
        lamp.type = Light::Type::Spot;
        lamp.group = Light::Group::Emergency;
        lamp.position = {mx(x), kHeight - 0.2f, mz(kMid)};
        lamp.direction = {0.0f, -1.0f, 0.0f};
        lamp.color = {1.4f, 0.45f, 0.25f};
        lamp.outerCutoffDegrees = 55.0f;
        lamp.enabled = false;
        f.lights.push_back(lamp);
    }

    flatten(f.root, f.objects);
    size_t leaf = 0;
    for (size_t i = 0; i < f.objects.size(); ++i)
        if (f.objects[i].name == "hoja" && leaf++ % 2 == 0) f.doors.at(leaf / 2).object = i;

    f.centre = {mx(1000), 1.0f, mz(kMid)};
    f.freeStart = {mx(200), 1.6f, mz(kMid)};
    f.cartSpot = {mx(875), 0.0f, mz(kMid)};  // beside the central stairs, where most people converge
    return f;
}
