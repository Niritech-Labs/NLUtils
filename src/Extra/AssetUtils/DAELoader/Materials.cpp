// COLLADALoader_Materials.cpp
#include "../../../../include/NLUtils/Extra/AssetsUtils.hpp"
#include <sstream>
#include <cmath>
#include <algorithm>
#include <cstdlib>

static std::string trimCopy(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static std::string resolveImagePath(const pugi::xml_node& docRoot, std::string ref) {
    ref = trimCopy(ref);
    if (ref.empty()) return "";
    // init_from может ссылаться на id картинки из library_images
    auto libImages = docRoot.child("COLLADA").child("library_images");
    if (libImages) {
        for (auto img : libImages.children("image")) {
            if (ref == img.attribute("id").as_string()) {
                auto initFrom = img.child("init_from");
                if (initFrom) {
                    ref = trimCopy(initFrom.text().as_string());
                }
                break;
            }
        }
    }
    if (ref.rfind("file://", 0) == 0) ref.erase(0, 7);
    // %20 и т.п.
    std::string decoded;
    decoded.reserve(ref.size());
    for (size_t i = 0; i < ref.size(); ++i) {
        if (ref[i] == '%' && i + 2 < ref.size()) {
            char hex[3] = { ref[i + 1], ref[i + 2], 0 };
            char* end = nullptr;
            long v = std::strtol(hex, &end, 16);
            if (end && *end == 0) { decoded.push_back((char)v); i += 2; continue; }
        }
        decoded.push_back(ref[i]);
    }
    return decoded;
}

Material COLLADALoader::parseMaterial(const pugi::xml_node& materialNode) {
    Material mat;
    mat.name = materialNode.attribute("name").as_string();
    if (mat.name.empty()) mat.name = materialNode.attribute("id").as_string();

    auto effectNode = materialNode.child("instance_effect");
    if (!effectNode) return mat;

    std::string effectUrl = effectNode.attribute("url").as_string();
    if (!effectUrl.empty() && effectUrl[0] == '#') effectUrl.erase(0, 1);

    auto doc = materialNode.root();
    auto libEffects = doc.child("COLLADA").child("library_effects");
    if (!libEffects) return mat;

    auto effect = libEffects.find_child_by_attribute("effect", "id", effectUrl.c_str());
    if (!effect) return mat;

    auto profile = effect.child("profile_COMMON");
    if (!profile) return mat;

    auto technique = profile.child("technique");
    if (!technique) return mat;

    auto shader = technique.child("phong");
    if (!shader) shader = technique.child("lambert");
    if (!shader) shader = technique.child("blinn");
    if (!shader) return mat;

    // Текстура: <texture texture="samplerSid"/> -> sampler2D.source -> surface.init_from -> image
    auto resolveTexture = [&](const pugi::xml_node& texture) -> std::string {
        if (!texture) return "";
        std::string texSampler = texture.attribute("texture").as_string();
        for (auto newparam : profile.children("newparam")) {
            if (texSampler != newparam.attribute("sid").as_string()) continue;
            auto sampler = newparam.child("sampler2D");
            if (!sampler) continue;
            auto source = sampler.child("source");
            if (!source) continue;
            std::string surfId = trimCopy(source.text().as_string());
            for (auto np : profile.children("newparam")) {
                if (surfId != np.attribute("sid").as_string()) continue;
                auto surface = np.child("surface");
                if (!surface) continue;
                auto initFrom = surface.child("init_from");
                if (initFrom) return resolveImagePath(doc, initFrom.text().as_string());
            }
        }
        return "";
    };

    auto diffuse = shader.child("diffuse");
    if (diffuse) {
        auto color = diffuse.child("color");
        if (color) {
            std::stringstream ss(color.text().as_string());
            ss >> mat.diffuse.r >> mat.diffuse.g >> mat.diffuse.b;
        }
        auto texture = diffuse.child("texture");
        if (texture) {
            mat.diffuseMap = resolveTexture(texture);
        }
    }

    auto ambient = shader.child("ambient");
    if (ambient) {
        auto color = ambient.child("color");
        if (color) {
            std::stringstream ss(color.text().as_string());
            ss >> mat.ambient.r >> mat.ambient.g >> mat.ambient.b;
        }
    }

    auto specular = shader.child("specular");
    if (specular) {
        auto color = specular.child("color");
        if (color) {
            std::stringstream ss(color.text().as_string());
            ss >> mat.specular.r >> mat.specular.g >> mat.specular.b;
        }
        auto texture = specular.child("texture");
        if (texture) {
            mat.specularMap = resolveTexture(texture);
        }
    }

    auto emission = shader.child("emission");
    if (emission) {
        auto color = emission.child("color");
        if (color) {
            std::stringstream ss(color.text().as_string());
            float r = 0, g = 0, b = 0;
            ss >> r >> g >> b;
            mat.emission = (r + g + b) / 3.0f;
        }
        auto texture = emission.child("texture");
        if (texture) {
            mat.emissiveMap = resolveTexture(texture);
        }
    }

    auto bump = shader.child("bump");
    if (bump) {
        auto texture = bump.child("texture");
        if (texture) {
            mat.normalMap = resolveTexture(texture);
        }
    }

    auto shininess = shader.child("shininess");
    if (shininess) {
        auto floatNode = shininess.child("float");
        if (floatNode) {
            try {
                mat.shininess = std::stof(trimCopy(floatNode.text().as_string()));
                mat.roughness = std::clamp(std::sqrt(2.0f / (mat.shininess + 2.0f)), 0.04f, 1.0f);
            } catch (...) {}
        }
    }

    auto transparency = shader.child("transparency");
    if (transparency) {
        auto floatNode = transparency.child("float");
        if (floatNode) {
            try {
                float t = std::clamp(std::stof(trimCopy(floatNode.text().as_string())), 0.0f, 1.0f);
                bool rgbZero = false;
                auto transparent = shader.child("transparent");
                if (transparent) {
                    std::string opaque = transparent.attribute("opaque").as_string();
                    rgbZero = (opaque == "RGB_ZERO");
                }
                mat.opacity = rgbZero ? (1.0f - t) : t;
                if (mat.opacity < 1.0f) mat.type = 1;
            } catch (...) {}
        }
    }

    return mat;
}
