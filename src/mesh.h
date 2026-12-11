#ifndef MESH_H
#define MESH_H

#include "bvh.h"
#include "triangle.h"

#include <charconv>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

inline std::size_t obj_index(const std::string& text, std::size_t count) {
    int index = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), index);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size() || index == 0) {
        throw std::runtime_error("Invalid OBJ index");
    }
    // OBJ starts at 1, negative indices count from the end
    long long resolved;
    if (index > 0) {
        resolved = static_cast<long long>(index) - 1;
    } else {
        resolved = static_cast<long long>(count) + index;
    }
    if (resolved < 0 || static_cast<unsigned long long>(resolved) >= count) {
        throw std::runtime_error("OBJ index out of range");
    }
    return static_cast<std::size_t>(resolved);
}

inline void parse_obj_corner(const std::string& corner, bool textured, std::size_t vertex_count, std::size_t uv_count,
                             std::size_t& vertex_index, std::size_t& uv_index) {
    const auto slash = corner.find('/');
    const bool has_texture_index = slash != std::string::npos;
    const bool has_extra_slash = textured && corner.find('/', slash + 1) != std::string::npos;
    if (has_texture_index != textured || has_extra_slash) {
        throw std::runtime_error("Use vertex or vertex/texture indices for every corner");
    }
    vertex_index = obj_index(corner.substr(0, slash), vertex_count);
    if (textured) uv_index = obj_index(corner.substr(slash + 1), uv_count);
}

inline void add_obj_face(std::istream& fields, const std::vector<point3>& vertices,
                         const std::vector<triangle::uv>& uvs,
                         const std::shared_ptr<material>& mat, hittable_list& triangles) {
    // Only triangle faces
    std::string corners[3], extra;
    if (!(fields >> corners[0] >> corners[1] >> corners[2]) || (fields >> extra)) {
        throw std::runtime_error("Faces must have three vertices");
    }
    std::size_t vertex_indices[3];
    std::size_t uv_indices[3] = {};
    const bool textured = corners[0].find('/') != std::string::npos;
    for (int i = 0; i < 3; ++i) {
        parse_obj_corner(corners[i], textured, vertices.size(), uvs.size(), vertex_indices[i], uv_indices[i]);
    }
    if (textured) {
        triangles.add(std::make_shared<triangle>(vertices[vertex_indices[0]], vertices[vertex_indices[1]],
            vertices[vertex_indices[2]], uvs[uv_indices[0]], uvs[uv_indices[1]], uvs[uv_indices[2]], mat));
    } else {
        triangles.add(std::make_shared<triangle>(
            vertices[vertex_indices[0]], vertices[vertex_indices[1]], vertices[vertex_indices[2]], mat));
    }
}

inline hittable_list read_obj(std::istream& input, const std::string& name, const std::shared_ptr<material>& mat) {
    if (!mat) throw std::invalid_argument("Mesh material can't be null");
    std::vector<point3> vertices;
    std::vector<triangle::uv> uvs;
    hittable_list triangles;
    std::string line;
    int line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        const auto comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        std::istringstream fields(line);
        std::string type;
        if (!(fields >> type)) continue;
        try {
            if (type == "v") {
                double x, y, z;
                std::string extra;
                if (!(fields >> x >> y >> z) || (fields >> extra) ||
                    !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
                    throw std::runtime_error("Expected three vertex coordinates");
                }
                vertices.emplace_back(x, y, z);
            } else if (type == "vt") {
                double u, v;
                std::string extra;
                if (!(fields >> u >> v) || (fields >> extra) || !std::isfinite(u) || !std::isfinite(v)) {
                    throw std::runtime_error("Expected two texture coordinates");
                }
                uvs.push_back({u, v});
            } else if (type == "f") {
                add_obj_face(fields, vertices, uvs, mat, triangles);
            } else if (type != "o" && type != "g") {
                throw std::runtime_error("Unsupported OBJ record: " + type);
            }
        } catch (const std::runtime_error& e) {
            throw std::runtime_error(name + ":" + std::to_string(line_number) + ": " + e.what());
        } catch (const std::invalid_argument& e) {
            throw std::runtime_error(name + ":" + std::to_string(line_number) + ": " + e.what());
        }
    }
    if (input.bad() || !input.eof()) throw std::runtime_error("Can't read OBJ file: " + name);
    if (triangles.get_objects().empty()) throw std::runtime_error("OBJ has no triangles: " + name);
    return triangles;
}

inline std::shared_ptr<hittable> load_obj(const std::string& filename, const std::shared_ptr<material>& mat) {
    std::ifstream input(filename);
    if (!input) throw std::runtime_error("Can't open OBJ file: " + filename);
    return std::make_shared<bvh_node>(read_obj(input, filename, mat));
}

#endif
