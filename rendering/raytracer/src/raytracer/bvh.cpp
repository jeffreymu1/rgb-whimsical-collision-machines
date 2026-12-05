#include "bvh.h"
#include <algorithm>
#include <numeric>


//computer world space bounding box enclosing one prim and transform all corners of canon bb
BVH::AABB BVH::boundsForShape(const RenderShapeData &shape) {
    AABB box;

    for (int x : {-1, 1}) {
        for (int y : {-1, 1}) {
            for (int z : {-1, 1}) {
                glm::vec4 corner(0.5f*x, 0.5f*y, 0.5f*z,1.0f);

                glm::vec3 worldCorner = glm::vec3(shape.ctm * corner);

                box.min = glm::min(box.min, worldCorner);
                box.max = glm::max(box.max, worldCorner);
            }
        }
    }

    return box;
}


//intersect ray witht he box sides
bool BVH::intersectBox(const Ray &ray, const AABB &box, float closestT, float &entryT) {
    //only consider ray ahead of origin and ignore anyhtong beyond best surface hit
    float tenter = 0.0f;
    float texit = closestT;

    for (int axis = 0; axis < 3; ++axis) {
        float origin = ray.origin[axis];
        float direction = ray.direction[axis];

        if (direction == 0.0f) {
            if (origin < box.min[axis] || origin > box.max[axis]) return false;
            continue;
        }

        float t1 = (box.min[axis] - origin) / direction;
        float t2 = (box.max[axis] - origin) / direction;

        if (t1 > t2) std::swap(t1, t2);

        //intersect current interval with axis interval
        tenter = std::max(tenter, t1);
        texit = std::min(texit, t2);

        if (tenter > texit) return false;
    }

    entryT = tenter;
    return true;
}

//need something to prep obj bonds and indices and recur tree
void BVH::build(const std::vector<RenderShapeData> &shapes) {
    m_nodes.clear();
    m_shapeBounds.clear();
    m_indices.clear();
    m_root = -1;

    if (shapes.empty()) return;

    m_shapeBounds.reserve(shapes.size());

    for (const RenderShapeData &shape : shapes) m_shapeBounds.push_back(boundsForShape(shape));

    m_indices.resize(shapes.size());

    std::iota(m_indices.begin(), m_indices.end(), 0);

    m_root = buildNode(0, static_cast<int>(m_indices.size()));
}

//build subtree

//for each group
// calc box enclosing?
//if 8 or fever make leaf
//choose logest axis ad partition into two equal sized groups? recursive biuild

int BVH::buildNode(int begin, int end) {
    int nodeIndex = static_cast<int>(m_nodes.size());
    m_nodes.emplace_back();

    AABB bounds;

    //combine objects' boxes into one box englosing group
    for (int i = begin; i < end; ++i) {
        int shapeIndex = m_indices[i];
        const AABB &box = m_shapeBounds[shapeIndex];

        bounds.min = glm::min(bounds.min, box.min);
        bounds.max = glm::max(bounds.max, box.max);
    }

    m_nodes[nodeIndex].bounds = bounds;

    int count = end - begin;

    //stop the subdivision of small groups
    if (count <= 8) {
        m_nodes[nodeIndex].begin = begin;
        m_nodes[nodeIndex].end = end;
        return nodeIndex;
    }

    glm::vec3 extent = bounds.max - bounds.min;

    int axis = 0;

    if (extent.y > extent[axis]) axis = 1;
    if (extent.z > extent[axis]) axis = 2;

    int middle = begin + count / 2;

    //are we allwoed to use this
    //partition object indices around the median box center
    std::nth_element(
        m_indices.begin() + begin,
        m_indices.begin() + middle,
        m_indices.begin() + end,
        [this, axis](int a, int b) {
            const AABB &boxA = m_shapeBounds[a];
            const AABB &boxB = m_shapeBounds[b];

            float centerA = 0.5f * boxA.min[axis] + 0.5f * boxA.max[axis];
            float centerB = 0.5f * boxB.min[axis] + 0.5f * boxB.max[axis];

            return centerA < centerB;
        }
    );

    //recur
    int left = buildNode(begin, middle);
    int right = buildNode(middle, end);

    m_nodes[nodeIndex].left = left;
    m_nodes[nodeIndex].right = right;

    return nodeIndex;
}


BVH::Hit BVH::intersect(const Ray &worldRay, const std::vector<RenderShapeData> &shapes) const {
    Hit best;

    if (m_root != -1) traverse(m_root, worldRay, shapes, best);

    return best;
}


//need to actually skip boxes ray cant hit or mises
void BVH::traverse(int nodeIndex, const Ray &worldRay, const std::vector<RenderShapeData> &shapes, Hit &best) const {
    const Node &node = m_nodes[nodeIndex];

    float entryT;

    //reject
    if (!intersectBox(worldRay,node.bounds, best.objectHit.t, entryT)) return;

    if (node.isLeaf()) {
        for (int i = node.begin; i < node.end; ++i) {
            int shapeIndex = m_indices[i];
            const RenderShapeData &shape = shapes[shapeIndex];

            Ray objectRay;

            objectRay.origin = glm::vec3(shape.ictm * glm::vec4(worldRay.origin, 1.0f));
            objectRay.direction = glm::vec3(shape.ictm * glm::vec4(worldRay.direction, 0.0f));

            auto hit = Intersections::intersectPrimitive(objectRay, shape.primitive.type);

            if (hit.hit && hit.t < best.objectHit.t) {
                best.shapeIndex = shapeIndex;
                best.objectHit = hit;
            }
        }

        return;
    }

    float leftEntry;
    float rightEntry;

    bool hitsLeft = intersectBox(worldRay, m_nodes[node.left].bounds, best.objectHit.t, leftEntry);
    bool hitsRight = intersectBox(worldRay, m_nodes[node.right].bounds, best.objectHit.t, rightEntry);

    if (hitsLeft && hitsRight) {
        int first = node.left;
        int second = node.right;

        if (rightEntry < leftEntry) std::swap(first, second);

        traverse(first, worldRay, shapes, best);
        traverse(second, worldRay, shapes, best);

    }

    else if (hitsLeft) traverse(node.left, worldRay, shapes, best);
    else if (hitsRight) traverse(node.right, worldRay, shapes, best);
}