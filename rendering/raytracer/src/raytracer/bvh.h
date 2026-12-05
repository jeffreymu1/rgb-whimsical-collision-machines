#ifndef BVH_H
#define BVH_H

#include "ray.h"
#include "intersections.h"
#include "utils/sceneparser.h"
#include <limits>
#include <vector>

class BVH {
public:
    struct Hit {
        int shapeIndex = -1;
        Intersections::ObjectHit objectHit;
    };

    void build(const std::vector<RenderShapeData> &shapes);

    Hit intersect(const Ray &worldRay, const std::vector<RenderShapeData> &shapes) const;

private:
    struct AABB {
        glm::vec3 min{std::numeric_limits<float>::infinity()};
        glm::vec3 max{-std::numeric_limits<float>::infinity()};
    };

    struct Node {
        AABB bounds;

        int left = -1;
        int right = -1;

        int begin = 0;
        int end = 0;

        bool isLeaf() const {return left == -1;}
    };

    std::vector<Node> m_nodes;
    std::vector<AABB> m_shapeBounds;
    std::vector<int> m_indices;

    int m_root = -1;

    static AABB boundsForShape(const RenderShapeData &shape);

    static bool intersectBox(const Ray &ray, const AABB &box, float closestT, float &entryT);

    int buildNode(int begin, int end);

    void traverse(int nodeIndex, const Ray &worldRay, const std::vector<RenderShapeData> &shapes, Hit &best) const;
};

#endif // BVH_H
