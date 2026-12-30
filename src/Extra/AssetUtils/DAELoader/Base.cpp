#include "../../../../include/NLUtils/Extra/AssetsUtils.hpp"
#include <sstream>
#include <filesystem>
#include <algorithm>

void COLLADALoader::Setup(NLLogger* logger, bool production) {
    Logger = logger;
}

static std::string trimStr(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static std::string resolveMapPath(const std::filesystem::path& baseDir, std::string p) {
    p = trimStr(p);
    if (p.empty()) return "";
    std::replace(p.begin(), p.end(), '\\', '/');
    std::filesystem::path pp(p);
    if (pp.is_absolute()) return p;
    std::filesystem::path candidate = baseDir / pp;
    if (std::filesystem::exists(candidate)) return candidate.lexically_normal().string();
    return p;
}

Model COLLADALoader::LoadModel(const std::string path) {
    pugi::xml_document doc = xmlm.Read(path);
    Model model;
    if (doc.empty()) {
        if (Logger) Logger->Error("Failed to load COLLADA file: " + path, false, "ColladaLoader");
        return model;
    }

    std::filesystem::path daePath(path);
    std::filesystem::path baseDir = daePath.parent_path();
    model.name = daePath.stem().string();

    auto libGeom = doc.child("COLLADA").child("library_geometries");
    if (!libGeom) {
        if (Logger) Logger->Error("No library_geometries found.", false, "ColladaLoader");
        return model;
    }

    std::vector<TempVertex> allVertices;
    std::vector<int> allRawIndices;
    std::vector<SubMesh> allSubMeshes;
    std::unordered_map<std::string, int> materialIndexMap;

    for (auto geometry : libGeom.children("geometry")) {
        auto meshNode = geometry.child("mesh");
        if (!meshNode) continue;

        std::vector<TempVertex> geomVerts;
        std::vector<int> geomRawIndices;
        std::vector<SubMesh> geomSubs;
        if (!parseStaticGeometry(meshNode, geomVerts, geomRawIndices, geomSubs, materialIndexMap)) {
            continue;
        }

        std::string geomId = geometry.attribute("id").as_string();
        auto libControllers = doc.child("COLLADA").child("library_controllers");
        pugi::xml_node skinNode;
        for (auto ctrl : libControllers.children("controller")) {
            auto skin = ctrl.child("skin");
            if (skin) {
                std::string src = skin.attribute("source").as_string();
                if (!src.empty() && src[0] == '#') src.erase(0, 1);
                if (src == geomId) {
                    skinNode = skin;
                    break;
                }
            }
        }

        if (skinNode) {
            if (!parseSkinning(skinNode, model.skeleton, geomVerts)) {
                Logger->Warning("Failed to parse skinning for geometry: " + geomId, "ColladaLoader");
            } else {
                auto libScenes = doc.child("COLLADA").child("library_visual_scenes");
                auto sceneNode = libScenes.child("visual_scene");
                if (sceneNode) {
                    std::vector<int> parentIndices;
                    std::vector<glm::mat4> localBindPoses;
                    if (parseSkeletonHierarchy(sceneNode, model.skeleton.jointNames, parentIndices, localBindPoses)) {
                        model.skeleton.parentIndices = std::move(parentIndices);
                        model.skeleton.localBindPoses = std::move(localBindPoses);
                    } else {
                        Logger->Warning("Failed to parse skeleton hierarchy for geometry: " + geomId, "ColladaLoader");
                    }
                }
            }
        }

        int baseVertex = (int)allVertices.size();
        int baseRawIndex = (int)allRawIndices.size();
        for (auto& v : geomVerts) allVertices.push_back(v);
        for (auto idx : geomRawIndices) allRawIndices.push_back(idx + baseVertex);
        for (auto& sub : geomSubs) {
            sub.vertexStart += baseVertex;
            sub.rawIndexStart += baseRawIndex;
            allSubMeshes.push_back(sub);
        }
    }

    if (allVertices.empty()) {
        Logger->Error("No geometry loaded.", false, "ColladaLoader");
        return model;
    }

    std::unordered_map<VertexKey, int, VertexKeyHash> vertexCache;
    std::vector<unsigned int> finalIndices;
    finalIndices.reserve(allRawIndices.size());

    for (int rawIdx : allRawIndices) {
        const TempVertex& v = allVertices[rawIdx];
        VertexKey key{v.pos, v.normal, v.uv, v.jointIndices, v.jointWeights};
        auto it = vertexCache.find(key);
        if (it == vertexCache.end()) {
            int newIdx = (int)vertexCache.size();
            vertexCache[key] = newIdx;
            finalIndices.push_back(newIdx);
        } else {
            finalIndices.push_back(it->second);
        }
    }

    int vertexCount = (int)vertexCache.size();
    int vertexSize = 16 * sizeof(float);
    model.vertexBuffer.vertexCount = vertexCount;
    model.vertexBuffer.vertexSize = vertexSize;

    std::vector<float> flatData;
    flatData.reserve(vertexCount * 16);
    for (const auto& kv : vertexCache) {
        const VertexKey& key = kv.first;
        flatData.push_back(key.pos.x);
        flatData.push_back(key.pos.y);
        flatData.push_back(key.pos.z);
        flatData.push_back(key.normal.x);
        flatData.push_back(key.normal.y);
        flatData.push_back(key.normal.z);
        flatData.push_back(key.uv.x);
        flatData.push_back(key.uv.y);
        flatData.push_back((float)key.jointIndices.x);
        flatData.push_back((float)key.jointIndices.y);
        flatData.push_back((float)key.jointIndices.z);
        flatData.push_back((float)key.jointIndices.w);
        flatData.push_back(key.jointWeights.x);
        flatData.push_back(key.jointWeights.y);
        flatData.push_back(key.jointWeights.z);
        flatData.push_back(key.jointWeights.w);
    }
    model.vertexBuffer.data = std::move(flatData);

    VertexAttribute posAttr{VertexAttribute::POSITION, 3, 0, vertexSize};
    VertexAttribute normAttr{VertexAttribute::NORMAL, 3, 3 * sizeof(float), vertexSize};
    VertexAttribute uvAttr{VertexAttribute::TEXCOORD, 2, 6 * sizeof(float), vertexSize};
    VertexAttribute idxAttr{VertexAttribute::JOINT_INDICES, 4, 8 * sizeof(float), vertexSize};
    VertexAttribute wgtAttr{VertexAttribute::JOINT_WEIGHTS, 4, 12 * sizeof(float), vertexSize};
    model.vertexBuffer.attributes = {posAttr, normAttr, uvAttr, idxAttr, wgtAttr};

    model.indexBuffer.data = std::move(finalIndices);
    model.indexBuffer.count = (int)model.indexBuffer.data.size();

    for (auto& sub : allSubMeshes) {
        sub.indexStart = sub.rawIndexStart;
        sub.indexCount = sub.rawIndexCount;
    }
    model.subMeshes = std::move(allSubMeshes);

    auto libMaterials = doc.child("COLLADA").child("library_materials");
    std::unordered_map<std::string, std::string> idToName;
    if (libMaterials) {
        for (auto matNode : libMaterials.children("material")) {
            Material mat = parseMaterial(matNode);
            if (mat.name.empty()) continue;
            std::string id = matNode.attribute("id").as_string();
            if (!id.empty()) idToName[id] = mat.name;
            mat.diffuseMap  = resolveMapPath(baseDir, mat.diffuseMap);
            mat.normalMap   = resolveMapPath(baseDir, mat.normalMap);
            mat.specularMap = resolveMapPath(baseDir, mat.specularMap);
            mat.emissiveMap = resolveMapPath(baseDir, mat.emissiveMap);
            model.materials[mat.name] = mat;
        }
    }

    // primitive/@material — это symbol; ищем соответствие symbol -> имя материала:
    // напрямую по name, по id материала и через bind_material/instance_material.
    std::unordered_map<std::string, std::string> symbolToName;
    for (auto& kv : model.materials) symbolToName[kv.first] = kv.first;
    for (auto& kv : idToName) symbolToName[kv.first] = kv.second;
    auto libScenes = doc.child("COLLADA").child("library_visual_scenes");
    if (libScenes) {
        for (auto scene : libScenes.children("visual_scene")) {
            for (auto instGeom : scene.children("instance_geometry")) {
                auto bindMat = instGeom.child("bind_material");
                if (!bindMat) continue;
                auto techCommon = bindMat.child("technique_common");
                if (!techCommon) continue;
                for (auto instMat : techCommon.children("instance_material")) {
                    std::string symbol = instMat.attribute("symbol").as_string();
                    std::string target = instMat.attribute("target").as_string();
                    if (!target.empty() && target[0] == '#') target.erase(0, 1);
                    auto it = idToName.find(target);
                    if (!symbol.empty() && it != idToName.end())
                        symbolToName[symbol] = it->second;
                }
            }
        }
    }
    for (auto& sub : model.subMeshes) {
        auto it = symbolToName.find(sub.materialName);
        if (it != symbolToName.end()) sub.materialName = it->second;
    }

    auto libAnim = doc.child("COLLADA").child("library_animations");
    if (libAnim) {
        model.animations = parseAnimations(libAnim);
    }

    return model;
}